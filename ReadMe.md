Remote Audio Code

See my blog writeup for the overview.  https://www.electroninjection.com/2025/12/21/remote-audio-level-control/

This is code for 2 separate boards:  the Brain Board and the Panel Board.  

The panel board consists of 2 potentiometers feeding ADCs into an AtMega4808 and sending that signal to the Brain Board via UART, which is also a AtMega4808.  The Brain Board controls the audio level using DS1881Z-050+, I2C digital potentiometers.

The code is in Arduino using the https://github.com/MCUdude/MegaCoreX framework in PlatformIO.