#include <iostream>
#include <iomanip>
#include <string>
#include <conio.h>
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

	std::wstring sound_a = L"..\\..\\bmtouch3A.wav";
	
	FlyItAudioMasterVoice* master_voice_obj = new FlyItAudioMasterVoice(); // You only need one instance of this class
	std::wcout << "Master voice object initialized.." << std::endl;

	FlyItAudioSourceVoice* sound_a_player = new FlyItAudioSourceVoice(master_voice_obj, sound_a.c_str()); // Each sound needs its own source voice class.
	std::wcout << "Source voice object initialized.." << std::endl;
	
	while ( !_kbhit() ) // Run until a key is pressed
	{
		sound_a_player->Play();
		//sound_a_player->GetSourceVoice()->
		std::wcout << "Playing..." << std::endl;
		Sleep(2000);
		sound_a_player->ReloadAudio();
	}
	
	delete sound_a_player;
	delete master_voice_obj;
	std::wcout << "Deleted the master voice object. " << std::endl;
		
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
