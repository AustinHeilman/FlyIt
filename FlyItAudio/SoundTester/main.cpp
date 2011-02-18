#include <iostream>
#include <iomanip>
#include <string>
#include "FlyItAudio.h"

// Function prototypes
void ExampleOne(std::wstring sound_path, FlyItAudioMasterVoice* master_voice_obj);
void ExampleTwo(std::wstring sound_path, FlyItAudioMasterVoice* master_voice_obj);

void Header(int argc, char* argv[]);
void Footer();

int main(int argc, char* argv[]) 
{
	#ifndef _DEBUG
	ShowWindow(GetConsoleWindow(), SW_HIDE);
	#endif
	Header(argc, argv);

	std::wstring sound_a = L"..\\..\\6_Channel_ID.wav";
	
	FlyItAudioMasterVoice* master_voice_obj = new FlyItAudioMasterVoice(); // You only need one instance of this class
	std::wcout << "Master voice object initialized.." << std::endl;

	// First example of playing audio
	std::wcout << "-=[ Entering example one function ]=-" << std::endl;
	ExampleOne(sound_a, master_voice_obj);

	// Looping example
	std::wcout << "-=[ Entering example two function ]=-" << std::endl;
	ExampleTwo(sound_a, master_voice_obj);
	
	delete master_voice_obj;
	std::wcout << "Created the master voice object. " << std::endl;
		
	Footer();

	#ifndef _DEBUG
	ShowWindow(GetConsoleWindow(), SW_RESTORE);
	#endif

	return 0;
}

void Header(int argc, char* argv[])
{
	std::wcout << "Running:" << argv[0] << std::endl;
	std::wcout << "Arguments:" << std::endl;
	for ( int i=0; i < argc; ++i )
	{
		std::wcout << std::setw(3) << std::setfill(L' ') << i << " : " << argv[i] << std::endl;
	}
	
	std::wcout << std::setw(80) << std::setfill(L'Í') << "Í" << std::endl;
}

void Footer()
{
	std::wcout << std::endl << std::setw(80) << std::setfill(L'Í') << "Í";
	std::wcout << "Execution complete." << std::endl;
}

void ExampleOne(std::wstring sound_path, FlyItAudioMasterVoice* master_voice_obj)
{
	FlyItAudioSourceVoice* sound_a_player = new FlyItAudioSourceVoice(master_voice_obj, sound_path.c_str()); // Each sound needs its own source voice class.
	std::wcout << "Created the sound player object. " << std::endl;

	master_voice_obj->SetMasterVolume(1.0); // You can set a global volume for everything
	sound_a_player->SetVolume(1.0); // Set a volume for a specific sound

	std::wcout << "Playing 2 seconds of the sound directly through the API... " << std::endl;
	sound_a_player->GetSourceVoice()->Start(0); // This starts the sound directly through the DirectX API. You can also use the class's PlayBlocking()
	Sleep(1000);
	std::wcout << "Adjusting pitch... " << std::endl;
	sound_a_player->GetSourceVoice()->SetFrequencyRatio(float(0.9));
	Sleep(2000);
	
	std::wcout << "Stopping the sound... " << std::endl;
	sound_a_player->GetSourceVoice()->Stop(0); // Stop the sound (itll have about 3 seconds left that wont play)
	
	std::wcout << "Sound stopped.. blocking audio will play in 3 seconds. " << std::endl;

	// There should be silence for 3 seconds
	Sleep(3000);

	// Then the sound begins to play again but blocks (unless escape is hit) 
	std::wcout << "Playing the sound blocking, now. " << std::endl;
	sound_a_player->GetSourceVoice()->SetFrequencyRatio(float(1.0));
	sound_a_player->PlayBlocking();

	// Free the memory up
	delete sound_a_player;
	std::wcout << "Deleted the sound player object. " << std::endl;
}

void ExampleTwo(std::wstring sound_path, FlyItAudioMasterVoice* master_voice_obj)
{
	FlyItAudioSourceVoice* sound_a_player = new FlyItAudioSourceVoice(master_voice_obj, sound_path.c_str()); // Each sound needs its own source voice class.
	std::wcout << "Created the sound player object. " << std::endl;

	XAUDIO2_BUFFER buffer = sound_a_player->GetBuffer();
	buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
	sound_a_player->SetBuffer(buffer);
	std::wcout << "Buffer settings updated to loop. " << std::endl;

	std::wcout << "Playing the sound on loop (non blocking). " << std::endl;
	sound_a_player->Play();

	Sleep(10000); // Wait 10 seconds to demonstrate looping.
	std::wcout << "Stopping the playing. " << std::endl;
	sound_a_player->Stop();

	Sleep(300);

	// Free the memory up
	delete sound_a_player;
	std::wcout << "Deleted the sound player object. " << std::endl;
}
