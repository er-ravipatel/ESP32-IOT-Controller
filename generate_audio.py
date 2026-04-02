"""
Generate MP3 audio files for the ESP32 courier box.
Run: python generate_audio.py

Auto-installs gtts if not available.
Output: data/audio/*.mp3  (ready to upload via pio run --target uploadfs)
"""

import sys
import subprocess
import importlib

def ensure(package):
    try:
        importlib.import_module(package)
    except ImportError:
        print(f"Installing {package}...")
        subprocess.check_call([sys.executable, "-m", "pip", "install", package])
        print(f"{package} installed.")

ensure("gtts")

from gtts import gTTS
import os

output_dir = os.path.join("data", "audio")
os.makedirs(output_dir, exist_ok=True)

clips = {
    "received.mp3":        "Parcel received. Thank you. Please close and lock the door.",
    "close_door.mp3":      "Please close and lock the door.",
    "locked.mp3":          "Thank you. The door is now locked. Parcel is secure.",
    "unlocked.mp3":        "Lock opened.",
    "access_granted.mp3":  "Access granted.",
    "invalid_pin.mp3":     "Invalid PIN. Please try again.",
    "parcel_removed.mp3":  "Parcel removed.",
    # Digits for OTP audio playback
    "0.mp3": "0", "1.mp3": "1", "2.mp3": "2", "3.mp3": "3", "4.mp3": "4",
    "5.mp3": "5", "6.mp3": "6", "7.mp3": "7", "8.mp3": "8", "9.mp3": "9",
}

for filename, text in clips.items():
    path = os.path.join(output_dir, filename)
    print(f"Generating: {filename}  =>  '{text}'")
    tts = gTTS(text=text, lang="en", slow=False)
    tts.save(path)
    size = os.path.getsize(path)
    print(f"  Saved: {path}  ({size} bytes)")

print("\nAll audio files generated successfully.")
print("Now run: pio run --target uploadfs")
