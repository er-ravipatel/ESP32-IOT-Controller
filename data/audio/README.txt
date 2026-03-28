Place MP3 audio files in this folder before running: pio run --target uploadfs

Required files:
  received.mp3        - "Parcel received, please close the door"
  close_door.mp3      - "Please close and lock the door"
  locked.mp3          - "Thank you. Door is now locked."
  unlocked.mp3        - "Lock opened"
  access_granted.mp3  - "Access granted"
  invalid_pin.mp3     - "Invalid PIN"
  parcel_removed.mp3  - "Parcel removed"

How to generate:
  Option 1: Record your own voice and convert to MP3
  Option 2: Use Google TTS  - https://tts.google.com
  Option 3: Use ElevenLabs  - https://elevenlabs.io
  Option 4: Use gTTS (Python) - pip install gtts
            python -c "from gtts import gTTS; gTTS('Parcel received, please close the door').save('received.mp3')"

Keep each file under 100KB for best LittleFS performance.
