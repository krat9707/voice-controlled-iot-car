from __future__ import annotations

import json
from pathlib import Path
import queue
import threading
import time

from voice_controller import COMMANDS


class SpeechEngine:
    def __init__(self, controller, model_path: Path, device=None, disabled=False):
        self.controller = controller
        self.model_path = model_path
        self.device = int(device) if device is not None and str(device).isdigit() else device
        self.disabled = disabled
        self.done = threading.Event()
        self.thread = None
        self.model = None

    def state(self, message):
        with self.controller.lock:
            self.controller.mic_state = message

    def start(self):
        self.thread = threading.Thread(target=self.run, daemon=True, name="offline-speech")
        self.thread.start()

    def run(self):
        if self.disabled:
            self.state("Microphone disabled by launch option")
            return
        # Import/load only on first Enable, so manual driving works without a model.
        while not self.done.wait(0.05):
            with self.controller.lock:
                enabled = self.controller.voice_enabled
            if not enabled:
                with self.controller.lock:
                    if self.controller.mic_state.startswith(("Loading", "Listening")):
                        self.controller.mic_state = "Off"
                continue
            try:
                self.listen()
            except Exception as exc:
                self.controller.microphone_failed(f"Microphone unavailable: {exc}")

    def listen(self):
        import sounddevice as sd
        from vosk import KaldiRecognizer, Model, SetLogLevel

        if not (self.model_path / "am" / "final.mdl").is_file():
            raise RuntimeError("Run SETUP_WINDOWS.bat once while online to install the speech model")
        if self.model is None:
            self.state("Loading offline speech model…")
            SetLogLevel(-1)
            self.model = Model(str(self.model_path))
        info = sd.query_devices(self.device, "input")
        sample_rate = int(info["default_samplerate"])
        grammar = json.dumps(list(COMMANDS) + ["[unk]"])
        recognizer = KaldiRecognizer(self.model, sample_rate, grammar)
        recognizer.SetWords(True)
        audio = queue.Queue(maxsize=8)
        overflow = threading.Event()

        def callback(data, _frames, _audio_time, status):
            if status:
                overflow.set()
            with self.controller.lock:
                epoch = self.controller.voice_epoch
            try:
                audio.put_nowait((epoch, time.monotonic(), bytes(data)))
            except queue.Full:
                overflow.set()

        with self.controller.lock:
            epoch = self.controller.voice_epoch
            if not self.controller.voice_enabled:
                return
        with sd.RawInputStream(samplerate=sample_rate, blocksize=max(160, sample_rate // 20),
                               device=self.device, dtype="int16", channels=1, callback=callback):
            self.state(f"Listening · {info['name']}")
            while not self.done.is_set():
                with self.controller.lock:
                    if not self.controller.voice_enabled:
                        break
                    current_epoch = self.controller.voice_epoch
                try:
                    chunk_epoch, captured_at, data = audio.get(timeout=0.1)
                except queue.Empty:
                    continue
                if overflow.is_set() or time.monotonic() - captured_at > 0.35:
                    # Drop backed-up speech instead of executing old directions.
                    overflow.clear()
                    recognizer.Reset()
                    while not audio.empty():
                        try:
                            audio.get_nowait()
                        except queue.Empty:
                            break
                    self.controller.microphone_failed("Audio delayed or interrupted. Enable voice again.")
                    break
                if epoch != current_epoch:
                    recognizer.Reset()
                    epoch = current_epoch
                if chunk_epoch != epoch:
                    continue
                if recognizer.AcceptWaveform(data):
                    result = json.loads(recognizer.Result())
                    words = result.get("result", [])
                    confidence = min((word.get("conf", 0) for word in words), default=0)
                    text = result.get("text", "").strip()
                    if text:
                        self.controller.recognize(text, epoch=epoch, confidence=confidence)
                else:
                    partial = json.loads(recognizer.PartialResult()).get("partial", "")
                    if "stop" in partial.split() or partial == "halt":
                        self.controller.recognize(partial, epoch=epoch, partial=True)
                        recognizer.Reset()
        with self.controller.lock:
            if self.controller.mic_state.startswith("Listening"):
                self.controller.mic_state = "Off"

    def close(self):
        self.done.set()
        if self.thread:
            self.thread.join(timeout=1)
