from __future__ import annotations

import argparse
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
import socket
import threading
import time
from urllib.error import HTTPError, URLError
from urllib.parse import parse_qs, urlencode, urlsplit
from urllib.request import ProxyHandler, Request, build_opener
import webbrowser

ROOT = Path(__file__).resolve().parent
COMMANDS = {
    "forward": "F", "go forward": "F", "move forward": "F",
    "back": "B", "backward": "B", "backwards": "B", "reverse": "B",
    "go backward": "B", "move backward": "B",
    "left": "L", "turn left": "L", "right": "R", "turn right": "R",
    "stop": "S", "stop car": "S", "halt": "S",
}


class ControlError(Exception):
    def __init__(self, message: str, code: int = 409):
        super().__init__(message)
        self.code = code


class CarTransport:
    def __init__(self, address: str):
        parsed = urlsplit(address)
        if parsed.scheme != "http" or not parsed.hostname or parsed.username or parsed.password:
            raise ValueError("Car address must be an HTTP address without credentials")
        self.address = address.rstrip("/")
        # A Windows system proxy must not route local motor commands elsewhere.
        self.opener = build_opener(ProxyHandler({}))

    def call(self, path: str, fields: dict | None = None) -> dict:
        data = None if fields is None else urlencode(fields).encode("ascii")
        request = Request(self.address + path, data=data)
        if data is not None:
            request.add_header("Content-Type", "application/x-www-form-urlencoded")
        try:
            with self.opener.open(request, timeout=0.35) as response:
                return json.loads(response.read(65536))
        except HTTPError as exc:
            try:
                message = json.loads(exc.read(4096)).get("error", str(exc))
            except (ValueError, OSError):
                message = str(exc)
            raise ControlError(message, 503) from exc
        except (URLError, OSError, ValueError) as exc:
            raise ControlError("Car connection failed; click Reconnect", 503) from exc


@dataclass
class Client:
    sequence: int = 0
    gesture: int = 0
    blocked_through: int = -1


class Controller:
    HEARTBEAT = 0.12
    MANUAL_TIMEOUT = 0.55

    def __init__(self, transport, clock=time.monotonic):
        self.transport, self.clock = transport, clock
        self.lock = threading.RLock()
        self.io_lock = threading.RLock()
        self.wake = threading.Event()
        self.shutdown = threading.Event()
        self.clients: dict[int, Client] = {}
        self.next_client = secrets.randbelow(0x7FFFFFFE) + 1
        self.esp_sid = self.esp_sequence = 0
        self.owner: tuple[int, int] | None = None
        self.source = "idle"
        self.target = {"mode": "drive", "x": 0, "y": 0}
        self.manual_at = self.last_sent = self.last_status_at = 0.0
        self.voice_deadline = 0.0
        self.last_voice_action = ""
        self.voice_enabled = False
        self.voice_epoch = 0
        self.voice_owner = 0
        self.voice_seen = 0.0
        self.voice_ui_timeout = 3.0
        self.mic_state = "Off"
        self.heard = ""
        self.voice_message = "Enable voice, then speak one direction."
        self.preferences = {"speed": 150, "inner": 35, "pivot": False, "duration": 700}
        self.config = {"aIsLeft": True, "invertA": False, "invertB": False,
                       "leftPercent": 100, "rightPercent": 100}
        self.data = {"a": 0, "b": 0, "active": False, "reason": "Connect to car"}
        self.worker: threading.Thread | None = None
        self.revision = 0
        self.sent_revision = -1

    def _block_owner(self):
        if self.owner and self.owner[0] in self.clients:
            client = self.clients[self.owner[0]]
            client.blocked_through = max(client.blocked_through, self.owner[1])
        self.owner = None

    def _neutral(self, message="Stopped", *, disable_voice=False, reset_speech=True):
        self._block_owner()
        self.target = {"mode": "drive", "x": 0, "y": 0}
        self.source = "idle"
        self.voice_deadline = 0
        self.last_voice_action = ""
        if reset_speech:
            self.voice_epoch += 1
        self.revision += 1
        if disable_voice:
            self.voice_enabled = False
        self.voice_message = message
        self.wake.set()

    def _expire(self):
        now = self.clock()
        if self.source == "manual" and now - self.manual_at >= self.MANUAL_TIMEOUT:
            self._neutral("Manual command timed out; press a direction again.")
        if self.source == "voice" and now >= self.voice_deadline:
            self._neutral("Voice movement finished. Say the next direction.", reset_speech=False)
        if self.voice_enabled and now - self.voice_seen > self.voice_ui_timeout:
            if self.source == "voice":
                self._neutral("Voice page disconnected. Enable voice again.", disable_voice=True)
            else:
                self.voice_enabled = False
                self.voice_epoch += 1
                self.voice_message = "Voice page disconnected. Enable voice again."

    def _client(self, client_id: int, sequence: int | None = None) -> Client:
        if not self.esp_sid or client_id not in self.clients:
            raise ControlError("Controller disconnected; click Reconnect")
        client = self.clients[client_id]
        if sequence is not None:
            if not 0 < sequence <= 0xFFFFFFFF or sequence <= client.sequence:
                raise ControlError("Old command ignored")
            client.sequence = sequence
        return client

    def _voice_snapshot(self):
        return {"enabled": self.voice_enabled, "mic": self.mic_state,
                "heard": self.heard, "message": self.voice_message,
                "source": self.source, "connected": bool(self.esp_sid),
                "preferences": dict(self.preferences)}

    def snapshot(self):
        with self.lock:
            return {**self.data, "ok": True, "config": dict(self.config),
                    "voice": self._voice_snapshot(), "connected": bool(self.esp_sid)}

    def _record_data(self, data):
        self.data = {key: data.get(key, self.data.get(key))
                     for key in ("a", "b", "active", "reason")}
        if "config" in data:
            self.config = dict(data["config"])

    def _fail(self, message):
        with self.lock:
            old_sid = self.esp_sid
            self._neutral(message, disable_voice=True)
            self.esp_sid = 0
            self.clients.clear()
            self.data["reason"] = message
        if old_sid:
            try:
                self.transport.call("/api/stop", {"sid": old_sid})
            except ControlError:
                pass  # ESP's independent command watchdog remains in effect.

    def _flush_locked(self):
        # Caller holds io_lock; read the LATEST target after obtaining that lock.
        with self.lock:
            self._expire()
            if not self.esp_sid:
                raise ControlError("Car disconnected; click Reconnect", 503)
            self.esp_sequence += 1
            fields = {**self.target, "sid": self.esp_sid, "seq": self.esp_sequence}
            revision = self.revision
        try:
            data = self.transport.call("/api/drive", fields)
        except ControlError as exc:
            self._fail(str(exc))
            raise
        with self.lock:
            self._record_data(data)
            self.last_sent = self.clock()
            self.sent_revision = revision
        return self.snapshot()

    def flush(self):
        with self.io_lock:
            return self._flush_locked()

    def connect(self):
        with self.io_lock:
            with self.lock:
                # Refreshing either page stops motion; both pages can then coexist.
                self._neutral("Ready. Enable voice or hold a direction.", disable_voice=True)
                need_session = not self.esp_sid
            if need_session:
                try:
                    data = self.transport.call("/api/connect", {})
                except ControlError as exc:
                    self._fail(str(exc))
                    raise
                with self.lock:
                    self.esp_sid = int(data["sid"])
                    self.esp_sequence = 0
                    self._record_data(data)
            else:
                self._flush_locked()
            with self.lock:
                if len(self.clients) >= 64:
                    self.clients.clear()
                self.next_client = (self.next_client + 1) & 0x7FFFFFFF or 1
                client_id = self.next_client
                self.clients[client_id] = Client()
                data = self.snapshot()
                data["sid"] = client_id
                return data

    def manual(self, client_id, sequence, mode, x, y, gesture):
        if mode not in ("drive", "test") or not -255 <= x <= 255 or not -255 <= y <= 255:
            raise ControlError("Invalid motor demand", 400)
        if mode == "test" and x and y:
            raise ControlError("Test only one channel", 400)
        with self.lock:
            client = self._client(client_id, sequence)
            self._expire()
            if x or y:
                if gesture <= client.blocked_through or gesture < client.gesture or gesture < 1:
                    result = self.snapshot()
                    result["blocked"] = True
                    return result  # Cancel this old hold without requiring a new connection.
                new_owner = (client_id, gesture)
                if self.owner != new_owner or self.source != "manual":
                    self._block_owner()
                    self.voice_epoch += 1  # Drop speech captured before manual takeover.
                client.gesture = gesture
                self.owner = new_owner
                self.source = "manual"
                self.target = {"mode": mode, "x": x, "y": y}
                self.manual_at = self.clock()
                self.voice_deadline = 0
                self.voice_message = "Manual controls have priority."
                self.revision += 1
            else:
                self._neutral("Stopped. Voice listens for a fresh command.")
        return self.flush()

    def stop(self, client_id=None):
        with self.lock:
            if client_id is not None:
                owns_manual = self.owner and self.owner[0] == client_id
                owns_voice = self.voice_enabled and self.voice_owner == client_id
                if not owns_manual and not owns_voice:
                    return self.snapshot()  # Delayed unload of an older/idle page.
                self.clients.pop(client_id, None)
            self._neutral("Stopped.", disable_voice=client_id is not None)
            connected = bool(self.esp_sid)
        return self.flush() if connected else self.snapshot()

    def save_settings(self, client_id, sequence, config):
        fields = {}
        for key, low, high in (("aIsLeft", 0, 1), ("invertA", 0, 1), ("invertB", 0, 1),
                               ("leftPercent", 0, 100), ("rightPercent", 0, 100)):
            value = integer(config, key)
            if not low <= value <= high:
                raise ControlError("Invalid settings", 400)
            fields[key] = value
        with self.io_lock:
            with self.lock:
                self._client(client_id, sequence)
                self._neutral("Settings saved.")
            self._flush_locked()
            with self.lock:
                self.esp_sequence += 1
                fields.update(sid=self.esp_sid, seq=self.esp_sequence)
            try:
                data = self.transport.call("/api/settings", fields)
            except ControlError as exc:
                self._fail(str(exc))
                raise
            with self.lock:
                self._record_data(data)
            return self.snapshot()

    def voice_config(self, client_id, fields):
        values = {}
        for key, low, high in (("speed", 0, 255), ("inner", 0, 85),
                               ("pivot", 0, 1), ("duration", 300, 1500)):
            value = integer(fields, key)
            if not low <= value <= high:
                raise ControlError("Invalid voice setting", 400)
            values[key] = bool(value) if key == "pivot" else value
        with self.lock:
            self._client(client_id)
            self.preferences.update(values)
            if self.source == "voice":
                self.target = self._voice_target(self.last_voice_action)
                self.revision += 1
                self.wake.set()
            return self.snapshot()

    def voice_toggle(self, client_id, enabled):
        with self.lock:
            self._client(client_id)
            self._neutral("Listening. Say forward, backward, left, right or stop."
                          if enabled else "Voice off.")
            self.voice_enabled = enabled
            self.voice_owner = client_id
            self.voice_seen = self.clock()
        return self.flush()

    def voice_status(self, client_id=0):
        with self.lock:
            if client_id == self.voice_owner and client_id in self.clients:
                self.voice_seen = self.clock()
            return self.snapshot()

    def _voice_target(self, action):
        speed = self.preferences["speed"]
        inner = (speed * self.preferences["inner"] + 50) // 100
        if action == "F":
            x, y = speed, speed
        elif action == "B":
            x, y = -speed, -speed
        elif self.preferences["pivot"]:
            x, y = (-speed, speed) if action == "L" else (speed, -speed)
        else:
            x, y = (inner, speed) if action == "L" else (speed, inner)
        return {"mode": "drive", "x": x, "y": y}

    def recognize(self, text, *, epoch, confidence=1.0, partial=False):
        words = " ".join(text.lower().split())
        # A partial STOP may only remove motion. Partial directions never move.
        is_stop = "stop" in words.split() or words == "halt"
        with self.lock:
            if not self.voice_enabled:
                return False
            if is_stop:
                self.heard = words
                self._neutral("Voice STOP. Say a new command to move.")
                return True
            if partial:
                return False
            self.heard = words or "(no command)"
            if epoch != self.voice_epoch or self.source == "manual":
                return False
            action = COMMANDS.get(words)
            if action is None or confidence < 0.70 or "[unk]" in words:
                self.voice_message = "Unclear command ignored."
                return False
            if not self.esp_sid:
                return False
            self.source = "voice"
            self.owner = None
            self.last_voice_action = action
            self.target = self._voice_target(action)
            self.voice_deadline = self.clock() + self.preferences["duration"] / 1000
            self.voice_message = f"Voice {words}: {self.preferences['duration']} ms, then stop."
            self.revision += 1
            self.wake.set()
            return True

    def microphone_failed(self, message):
        with self.lock:
            self.mic_state = message
            # Loss of speech input must not keep an already accepted voice move running.
            if self.source == "voice":
                self._neutral(message, disable_voice=True)
            else:
                self.voice_enabled = False
                self.voice_epoch += 1
                self.voice_message = message

    def service_once(self):
        with self.lock:
            self._expire()
            now = self.clock()
            if not self.esp_sid:
                return
            should_send = self.sent_revision != self.revision or (
                self.source != "idle" and now - self.last_sent >= self.HEARTBEAT)
            should_poll = self.source == "idle" and now - self.last_status_at >= 1.0
        if should_send:
            self.flush()
        elif should_poll:
            with self.io_lock:
                # Do not delay a newly arrived motor command behind an idle poll.
                with self.lock:
                    if self.source != "idle":
                        return
                try:
                    data = self.transport.call("/api/status")
                except ControlError as exc:
                    self._fail(str(exc))
                    raise
                with self.lock:
                    self._record_data(data)
                    self.last_status_at = self.clock()

    def _run(self):
        while not self.shutdown.is_set():
            try:
                self.service_once()
            except ControlError:
                pass
            self.wake.wait(0.02)
            self.wake.clear()

    def start(self):
        self.worker = threading.Thread(target=self._run, daemon=True, name="motor-controller")
        self.worker.start()

    def close(self):
        self.shutdown.set()
        self.wake.set()
        with self.lock:
            self._neutral("Controller closed.", disable_voice=True)
        try:
            if self.esp_sid:
                self.flush()
        except ControlError:
            pass
        if self.worker:
            self.worker.join(timeout=1)


def integer(fields, name):
    try:
        text = str(fields[name])
        if len(text) > 12 or not text or text.strip() != text:
            raise ValueError
        if not text.lstrip("-").isdigit() or text.startswith("--"):
            raise ValueError
        return int(text)
    except (KeyError, ValueError, TypeError) as exc:
        raise ControlError(f"Invalid or missing {name}", 400) from exc


def make_handler(controller, html):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *_args):
            pass

        def handle(self):
            # Browsers cancel old fetches on STOP, reload or tab close. Windows
            # may report WinError 10053 on a write OR the next keep-alive read.
            # Finish only this disconnected browser session; keep serving others.
            try:
                super().handle()
            except (ConnectionError, TimeoutError):
                self.close_connection = True

        def reply(self, data, code=200, content_type="application/json"):
            payload = data if isinstance(data, bytes) else json.dumps(data).encode("utf-8")
            try:
                self.send_response(code)
                self.send_header("Content-Type", content_type)
                self.send_header("Content-Length", str(len(payload)))
                self.send_header("Cache-Control", "no-store")
                self.send_header("X-Content-Type-Options", "nosniff")
                self.end_headers()
                self.wfile.write(payload)
            except (ConnectionError, TimeoutError):
                # ConnectionError also includes ConnectionAbortedError (10053),
                # ConnectionResetError and BrokenPipeError. Never retry a reply
                # or replay a motor command after its browser socket has closed.
                self.close_connection = True

        def do_GET(self):
            path = urlsplit(self.path)
            if path.path == "/":
                return self.reply(html, content_type="text/html; charset=utf-8")
            if path.path == "/api/status":
                return self.reply(controller.snapshot())
            if path.path == "/voice/status":
                query = {k: v[-1] for k, v in parse_qs(path.query).items()}
                try:
                    return self.reply(controller.voice_status(integer(query, "sid") if "sid" in query else 0))
                except ControlError as exc:
                    return self.reply({"error": str(exc)}, exc.code)
            if path.path == "/favicon.ico":
                return self.reply(b"", 204, "image/x-icon")
            self.reply({"error": "Not found"}, 404)

        def do_POST(self):
            try:
                origin = self.headers.get("Origin")
                if origin and urlsplit(origin).netloc != self.headers.get("Host"):
                    raise ControlError("Cross-origin control is not allowed", 403)
                if self.headers.get("Sec-Fetch-Site") == "cross-site":
                    raise ControlError("Cross-site control is not allowed", 403)
                length = int(self.headers.get("Content-Length", "0"))
                if not 0 <= length <= 4096:
                    raise ControlError("Request too large", 413)
                fields = {k: v[-1] for k, v in parse_qs(
                    self.rfile.read(length).decode("ascii"), keep_blank_values=True).items()}
                path = urlsplit(self.path).path
                if path == "/api/connect":
                    result = controller.connect()
                elif path == "/api/drive":
                    result = controller.manual(integer(fields, "sid"), integer(fields, "seq"),
                        fields.get("mode"), integer(fields, "x"), integer(fields, "y"),
                        integer(fields, "gesture"))
                elif path == "/api/stop":
                    result = controller.stop(integer(fields, "sid") if "sid" in fields else None)
                elif path == "/api/settings":
                    result = controller.save_settings(integer(fields, "sid"), integer(fields, "seq"), fields)
                elif path == "/voice/config":
                    result = controller.voice_config(integer(fields, "sid"), fields)
                elif path == "/voice/toggle":
                    enabled = integer(fields, "enabled")
                    if enabled not in (0, 1):
                        raise ControlError("Invalid voice toggle", 400)
                    result = controller.voice_toggle(integer(fields, "sid"), bool(enabled))
                else:
                    raise ControlError("Not found", 404)
                self.reply(result)
            except ControlError as exc:
                self.reply({"error": str(exc)}, exc.code)
            except (ValueError, UnicodeError):
                self.reply({"error": "Invalid request"}, 400)

    return Handler


def load_html():
    source = (ROOT.parent / "ControlPage.h").read_text(encoding="utf-8")
    html = source.split('R"KRATPAGE(', 1)[1].rsplit(')KRATPAGE"', 1)[0]
    return html.replace("<script>", "<script>window.KRAT_PC_VOICE=true;</script><script>", 1).encode("utf-8")


def local_ip_for(car_address):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        host = urlsplit(car_address).hostname
        sock.connect((host, 80))  # Route selection only; sends no UDP payload.
        return sock.getsockname()[0]
    except OSError:
        return "<PC-Wi-Fi-IP>"
    finally:
        sock.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--car", default="http://192.168.4.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--share-phone", action="store_true", help="also serve the Android phone over local Wi-Fi")
    parser.add_argument("--model", type=Path, default=ROOT / "models" / "vosk-model-small-en-us-0.15")
    parser.add_argument("--device", help="microphone device index or a unique device-name substring")
    parser.add_argument("--list-devices", action="store_true")
    parser.add_argument("--no-browser", action="store_true")
    parser.add_argument("--no-mic", action="store_true", help="manual controls only; also useful for automated tests")
    args = parser.parse_args()
    if args.list_devices:
        import sounddevice as sd
        print(sd.query_devices())
        return
    from speech_engine import SpeechEngine
    controller = Controller(CarTransport(args.car))
    microphone = SpeechEngine(controller, args.model, args.device, disabled=args.no_mic)
    server = ThreadingHTTPServer(("0.0.0.0" if args.share_phone else "127.0.0.1", args.port),
                                make_handler(controller, load_html()))
    server.daemon_threads = True
    controller.start()
    microphone.start()
    print("\nKRAT offline voice controller")
    print(f"PC:      http://127.0.0.1:{args.port}")
    if args.share_phone:
        print(f"Android: http://{local_ip_for(args.car)}:{args.port}")
    print("Microphone: Windows PC. Enable voice on the page to start listening.")
    print("Keep this window open. Ctrl+C stops the car and exits.\n")
    if not args.no_browser:
        webbrowser.open(f"http://127.0.0.1:{args.port}")
    try:
        server.serve_forever(poll_interval=0.15)
    except KeyboardInterrupt:
        print("\nStopping controller...")
    finally:
        controller.close()
        microphone.close()
        server.server_close()


if __name__ == "__main__":
    main()
