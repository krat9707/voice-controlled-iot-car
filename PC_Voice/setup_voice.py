from pathlib import Path
import shutil
import tempfile
from urllib.request import urlopen
import zipfile

MODEL_NAME = "vosk-model-small-en-us-0.15"
MODEL_URL = "https://alphacephei.com/vosk/models/" + MODEL_NAME + ".zip"
ROOT = Path(__file__).resolve().parent


def install():
    models = ROOT / "models"
    destination = models / MODEL_NAME
    if (destination / "am" / "final.mdl").is_file():
        print("Offline English speech model is already installed.")
        return
    models.mkdir(exist_ok=True)
    print("Downloading the official Vosk English model (about 40 MB)...", flush=True)
    with tempfile.TemporaryDirectory(dir=models) as temporary:
        temporary = Path(temporary)
        archive = temporary / "model.zip"
        with urlopen(MODEL_URL, timeout=60) as source, archive.open("wb") as target:
            shutil.copyfileobj(source, target)
        with zipfile.ZipFile(archive) as source:
            bad_member = source.testzip()
            if bad_member:
                raise RuntimeError("Downloaded archive failed its integrity check")
            extract_root = temporary / "extracted"
            for item in source.infolist():
                path = extract_root / item.filename
                if not path.resolve().is_relative_to(extract_root.resolve()):
                    raise RuntimeError("Unexpected path in model archive")
            source.extractall(extract_root)
        extracted = extract_root / MODEL_NAME
        if not (extracted / "am" / "final.mdl").is_file():
            raise RuntimeError("Downloaded model is incomplete")
        if destination.exists():
            shutil.rmtree(destination)
        shutil.move(str(extracted), str(destination))
    print("Ready. After joining krat_iot_car Wi-Fi, run START_VOICE.bat.")


if __name__ == "__main__":
    try:
        install()
    except Exception as error:
        print(f"Setup failed: {error}\nReconnect to the internet and run setup again.")
        raise SystemExit(1)
