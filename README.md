# FlyIt

Archive of two small C++ projects I wrote in early 2011 for FlyIt, a flight-simulation
add-on company (now defunct), targeting Microsoft Flight Simulator X (FSX). It is Visual C++ from the 2008-2010 era; the solutions
are in Visual Studio 2010 format and build 32-bit (x86).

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

## Design note
FlyIt's developer was a C programmer who wrote procedural, script-like code, so these libraries
are deliberately thin C++ wrappers with a small, plain interface (`Play()`, `Stop()`,
`SetPitch()`, `MakeNMEAString()`) that can be used without knowing much C++.

## Later cleanup
In 2026 I went back through the code and fixed the bugs and leaks I found, keeping the public
interface the same. See the git log for details. Fixes included:
- `SimClass`: removed `delete this` in the destructor, initialised members, added the missing
  `MAGVAR` data definition and a real disconnect.
- NMEA output: zero-padded time and coordinates, full coordinate precision, a correct date field in
  GPRMC, and correct checksums (the hardcoded GPGSA checksum was wrong). Verified by recomputing the checksums.
- `FlyItAudio`: initialised and null-checked all resource pointers, fixed a double `DestroyVoice`,
  stopped keeping a dangling filename pointer, balanced COM init/uninit, and made the classes non-copyable.
- `SoundTester` takes the WAV path on the command line instead of a hardcoded path.

The cleanup sticks to C++03 so it still builds with the original Visual C++ 2008/2010 compilers, but I did not
have those available. The audio library and NMEA code were compiled with a current MSVC and the NMEA output was checked. The SimConnect and
serial-port code could not be built or run here (no SDK, no FSX, no GPS), so that part is untested.

## Not included (third-party files you must supply)

| Dependency | Used by | Where to get it |
|---|---|---|
| DirectX SDK (June 2010), found through `DXSDK_DIR` | FlyItAudio | Microsoft (XAudio2 headers and libs, and `dxsdkver.h` used by DXUT) |
| SimConnect (`SimConnect.h`, `SimConnect.lib`) | SimConnectGPS | Microsoft FSX SDK |
| `CSerialPort` (`SerialPort.cpp/.h`) by PJ Naughter, 2008 version | SimConnectGPS | https://www.naughter.com / the author's GitHub. Check its current license. |
| A `.wav` file to play | FlyItAudio / SoundTester | Any sound file. The path is hardcoded in `SoundTester/main.cpp`. |

## Credits
- `FlyItAudio/FlyItAudio/DXUT*` and `SDKwavefile.*` are from Microsoft's DirectX SDK samples (Copyright Microsoft Corporation).
- Serial port and SimConnect: see above.

Everything else was written by Austin Heilman.
