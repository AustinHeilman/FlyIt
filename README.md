# FlyIt

Archive of two small C++ projects I wrote in early 2011 for FlyIt, a flight-simulation
add-on company (now defunct), targeting Microsoft Flight Simulator X (FSX) and Visual Studio 2010.

This is historical work, published as-is. It is not maintained and has not been built
in many years. The history was converted from the original SVN repository
(commit messages read "Imported from SVN rNNN").

## Projects

### FlyItAudio
A sound library built on XAudio2 for FlyIt's developer to use in their simulator add-ons.
`SoundTester` is a small console harness for exercising it. It is
Windows-only and uses wave-file loading code from the DirectX SDK samples.

### SimConnectGPS
Simulates a GPS receiver for a Garmin handheld. It reads the aircraft's position from FSX
through SimConnect, formats it as NMEA 0183 sentences (e.g. RMC, GSA), and sends them over a serial
port so the Garmin shows the simulated flight.

## Not included (third-party files you must supply)

| Dependency | Used by | Where to get it |
|---|---|---|
| SimConnect (`SimConnect.h`, `SimConnect.lib`) | SimConnectGPS | Microsoft FSX SDK |
| `CSerialPort` (`SerialPort.cpp/.h`) by PJ Naughter, 2008 version | SimConnectGPS | https://www.naughter.com / the author's GitHub. Check its current license. |
| A `.wav` file to play | FlyItAudio / SoundTester | Any sound file. The path is hardcoded in `SoundTester/main.cpp`. |

## Credits
- `FlyItAudio/FlyItAudio/DXUT*` and `SDKwavefile.*` are from Microsoft's DirectX SDK samples (Copyright Microsoft Corporation).
- Serial port and SimConnect: see above.

Everything else was written by Austin Heilman.
