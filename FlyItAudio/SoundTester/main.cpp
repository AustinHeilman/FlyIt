// SoundTester - small console harness for the FlyItAudio library.
//
// Usage: SoundTester <path-to-wav-file>
// Loops the sound and sweeps its pitch down until a key is pressed.

#include <windows.h>
#include <iostream>
#include <iomanip>
#include <string>
#include <conio.h>
#include "FlyItAudio.h"

static void Header(int argc, char* argv[]);
static void Footer();

int main(int argc, char* argv[]) 
{
	Header(argc, argv);

	if ( argc < 2 )
	{
		std::wcerr << L"Usage: SoundTester <path-to-wav-file>" << std::endl;
		return 1;
	}

	std::wstring sound_a = s2ws(argv[1]);

	// You only need one master voice. Each sound needs its own source voice.
	// Both live on the stack, so they are cleaned up on every exit path. Declaration
	// order matters: the source voice is destroyed first, then the master voice.
	FlyItAudioMasterVoice master_voice_obj;
	if ( !master_voice_obj.IsValid() )
	{
		std::wcerr << L"Could not initialize the audio engine." << std::endl;
		return 2;
	}
	std::wcout << L"Master voice object initialized.." << std::endl;

	FlyItAudioSourceVoice sound_a_player(&master_voice_obj, sound_a.c_str());
	if ( !sound_a_player.IsValid() )
	{
		std::wcerr << L"Could not load " << sound_a << std::endl;
		return 3;
	}
	std::wcout << L"Source voice object initialized.." << std::endl;

	sound_a_player.SetLooping(true);
	sound_a_player.Play();
	
	// Sweep the pitch from double speed down to half speed.
	double pitch = 2.0;
	while ( sound_a_player.IsPlaying() && !_kbhit() && pitch >= 0.5 )
	{
		sound_a_player.SetPitch((float)pitch);
		std::wcout << L"Playing... pitch " << pitch << std::endl;
		pitch -= 0.05;
		Sleep(300);
	}

	sound_a_player.Stop();
	Footer();
	return 0;
}

static void Header(int argc, char* argv[])
{
	std::wcout << L"Running: " << argv[0] << std::endl;
	std::wcout << L"Arguments:" << std::endl;
	for ( int i = 0; i < argc; ++i )
	{
		std::wcout << std::setw(3) << std::setfill(L' ') << i << L" : " << argv[i] << std::endl;
	}
	
	std::wcout << std::wstring(80, L'=') << std::endl;
}

static void Footer()
{
	std::wcout << std::wstring(80, L'=') << std::endl;
	std::wcout << L"Execution complete." << std::endl;
}
