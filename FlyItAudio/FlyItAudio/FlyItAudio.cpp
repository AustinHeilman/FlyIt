#include "FlyItAudio.h"
#include <Windows.h>
#include <iostream>

//--------------------------------------------------------------------------------------
// Helper macros
//--------------------------------------------------------------------------------------
#ifndef SAFE_DELETE_ARRAY
#define SAFE_DELETE_ARRAY(p) { if(p) { delete[] (p);   (p)=NULL; } }
#endif
#ifndef SAFE_RELEASE
#define SAFE_RELEASE(p)	  { if(p) { (p)->Release(); (p)=NULL; } }
#endif

/*--------------------------------------------------------------------------------------
// Forward declaration (Prototypes)
//--------------------------------------------------------------------------------------
*/

// Convert wstring to LPCWSTR (unicode... its the painful future. I miss ANSI)
std::wstring s2ws(const std::string& s)
{
	int len;
	int slength = (int)s.length() + 1;
	len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, 0, 0); 
	wchar_t* buf = new wchar_t[len];
	MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, buf, len);
	std::wstring r(buf);
	delete[] buf;
	return r;
}

/*--------------------------------------------------------------------------------------
// Class Code
//--------------------------------------------------------------------------------------
*/

#pragma region FlyItAudiomasterVoice
/*---------------
 * FlyItAudioMasterVoice::xyz
 * This comes first and is used by everything.
 * The master voice controls global audio volume, effects, etc.
 * All source voices must be attached to the mastering voice and the IXAudio2 object.
 *---------------
 */
FlyItAudioMasterVoice::FlyItAudioMasterVoice()
{
	CoInitializeEx(NULL, COINIT_MULTITHREADED);

	this->_flags = 0x0;
	/*
	#ifdef _DEBUG 
		_flags |= XAUDIO2_DEBUG_ENGINE;
	#endif
	*/
	
		HRESULT hr;
	if ( FAILED(hr = XAudio2Create(&this->_pXAudio2, this->_flags)) )
	{
		std::wcerr << "FlyItAudioMasterVoice::InitializeAudio() - Failed to init XAudio 2 engine. " << hr << std::endl;
	}
	//The mastering voices encapsulates an audio device, and is the ultimate destination for all audio that passes through an audio graph.
	if ( FAILED(hr = _pXAudio2->CreateMasteringVoice(&this->_pMasteringVoice)) )
	{
		std::wcerr << "FlyItAudioMasterVoice::InitializeAudio() - Failed to create mastering voice. " << hr << std::endl;
		SAFE_RELEASE(this->_pXAudio2);
	}
}

FlyItAudioMasterVoice::~FlyItAudioMasterVoice()
{
	if ( this->_pMasteringVoice != NULL )
		this->_pMasteringVoice->DestroyVoice();

	SAFE_RELEASE(this->_pXAudio2);
	CoUninitialize();
}

IXAudio2* FlyItAudioMasterVoice::GetIXAudio2Obj()
{
	return this->_pXAudio2;
}

IXAudio2MasteringVoice* FlyItAudioMasterVoice::GetMasteringVoiceObj()
{
	return this->_pMasteringVoice;
}

void FlyItAudioMasterVoice::SetMasterVolume(float volume)
{
	if ( this->_pMasteringVoice == NULL )
	{
		std::wcerr << "FlyItAudioMasterVoice::SetMasterVolume - Error - mastering voice is null. Thats naughty!" << std::endl;
		return;
	}

	this->_pMasteringVoice->SetVolume(volume);
}

float FlyItAudioMasterVoice::GetMasterVolume()
{
	if ( this->_pMasteringVoice == NULL )
	{
		std::wcerr << "FlyItAudioMasterVoice::GetMasterVolume - Error - mastering voice is null. Thats naughty!" << std::endl;
		return 0; // Should probably return -1000000 or something so the error is obvious.
	}
	
	float volume = 0;
	this->_pMasteringVoice->GetVolume(&volume);

	return volume;
}
#pragma endregion

#pragma region FlyItAudioSourceVoice
/*---------------
 * FlyItAudioSourceVoice::xyz
 * This is what XAudio2 uses to play a sound. 
 * It controls pitch, volume, starting, stopping, pausing, etc. at a local level.
 *---------------
 */
FlyItAudioSourceVoice::FlyItAudioSourceVoice(FlyItAudioMasterVoice* mastervoice_obj, LPCWSTR file_name)
{
	this->_mastervoice_obj = mastervoice_obj;
	this->_filename = file_name;

	InitializeClass();
}

FlyItAudioSourceVoice::~FlyItAudioSourceVoice()
{
	this->_source_voice->DestroyVoice();
	SAFE_DELETE_ARRAY(this->_pbWaveData);
}

IXAudio2SourceVoice* FlyItAudioSourceVoice::GetSourceVoice(void)
{
	return this->_source_voice;
}

HRESULT FlyItAudioSourceVoice::InitializeClass()
{
	HRESULT hr = S_OK;

	//
	// Locate the wave file
	//
	WCHAR strFilePath[MAX_PATH];
	if( FAILED(hr = FindMediaFileCch(strFilePath, MAX_PATH, this->_filename)) )
	{
		std::wcerr << "Failed to find media file: " << this->_filename << std::endl;
		return hr;
	}
	
	//
	// Read in the wave file
	//
	if( FAILED(hr = this->_wav.Open(strFilePath, NULL, WAVEFILE_READ)) )
	{
		std::wcerr << "Failed reading WAV file: " << hr << " " << this->_filename << std::endl;
		return hr;
	}
	
	// Get format of wave file
	this->_pwfx = this->_wav.GetFormat();

	// Calculate how many bytes and samples are in the wave
	this->_cbWaveSize = this->_wav.GetSize();

	// Read the sample data into memory
	this->_pbWaveData = new BYTE[this->_cbWaveSize]; // This is safely deleted when class is deleted by the SAFE_RELEASE macro.

	if( FAILED(hr = this->_wav.Read( this->_pbWaveData, this->_cbWaveSize, &this->_cbWaveSize)) )
	{
		std::cerr << "Failed to read WAV data: " << hr << std::endl;
		SAFE_DELETE_ARRAY( this->_pbWaveData );
		return hr;
	}

	// Create the source voice - check for null to prevent crashes first.
	if ( this->_mastervoice_obj == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::InitializeClass() - Error - mastervoice object is null. Thats naughty!" << std::endl;
		return hr;
	}
	else if ( this->_mastervoice_obj->GetIXAudio2Obj() == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::InitializeClass() - Error - mastervoice object's IXAudio2 property is null. Thats naughty!" << std::endl;
		return hr;
	}

	IXAudio2* pXaudio2 = this->_mastervoice_obj->GetIXAudio2Obj();
	this->_callback.AttachSourceVoice(this);

	if( FAILED(hr = pXaudio2->CreateSourceVoice( &this->_source_voice, this->_pwfx, 0, 50.0F, &this->_callback, NULL, NULL)) )
	{
		std::wcerr << "Error " << hr << " creating source voice." << std::endl;
		SAFE_DELETE_ARRAY( this->_pbWaveData );
		return hr;
	}

	// Source voice should be accessible to use now - but still needs an XAUDIO2_BUFFER structure.

	// Submit the wave sample data using an XAUDIO2_BUFFER structure
	XAUDIO2_BUFFER buffer = {0};
	buffer.pAudioData = this->_pbWaveData;
	buffer.Flags = XAUDIO2_END_OF_STREAM;  // tell the source voice not to expect any data after this buffer
	buffer.AudioBytes = this->_cbWaveSize;
	
	this->SetBuffer(buffer);

	return hr;
}

void FlyItAudioSourceVoice::ReloadAudio()
{
	// Put the buffer settings back in
	this->SetBuffer(this->GetBuffer());
}

void FlyItAudioSourceVoice::SetVolume(float volume)
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::SetVolume - Error - source voice is null. Thats naughty!" << std::endl;
		return;
	}
	this->_source_voice->SetVolume(volume);
}

float FlyItAudioSourceVoice::GetVolume()
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::GetVolume - Error - source voice is null. Thats naughty!" << std::endl;
		return 0; // Should probably return -1000000 or something so the error is obvious.
	}

	float volume = 0;
	this->_source_voice->GetVolume(&volume);
	return volume;
}

void FlyItAudioSourceVoice::SetPitch(float pitch)
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::SetPitch - Error - source voice is null. Thats naughty!" << std::endl;
		return;
	}
	this->_source_voice->SetFrequencyRatio(pitch);
}

float FlyItAudioSourceVoice::GetPitch()
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::GetPitch - Error - source voice is null. Thats naughty!" << std::endl;
		return 0; // Should probably return -1000000 or something so the error is obvious.
	}

	float pitch = 0;
	this->_source_voice->GetFrequencyRatio(&pitch);
	return pitch;
}

void FlyItAudioSourceVoice::SetNumLoops(UINT32 value)
{
	XAUDIO2_BUFFER buffer = this->GetBuffer();
	buffer.LoopCount = value;
	this->SetBuffer(buffer);
}

UINT32 FlyItAudioSourceVoice::GetNumLoops()
{
	XAUDIO2_BUFFER buffer = this->GetBuffer();
	return buffer.LoopCount;
}


void FlyItAudioSourceVoice::SetLooping(bool value)
{
	if ( value )
	{
			XAUDIO2_BUFFER buffer = this->GetBuffer();
			buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
			this->SetBuffer(buffer);
	}
	else
	{
		XAUDIO2_BUFFER buffer = this->GetBuffer();
		buffer.LoopCount = 0;
		this->SetBuffer(buffer);
	}
}

bool FlyItAudioSourceVoice::GetLooping()
{
	XAUDIO2_BUFFER buffer = this->GetBuffer();
	return ( buffer.LoopCount == XAUDIO2_LOOP_INFINITE );
}

HRESULT FlyItAudioSourceVoice::Play()
{
	HRESULT hr = S_OK;
	hr = this->_source_voice->Start(0);
	this->_isplaying = true;
	return hr;
}

HRESULT FlyItAudioSourceVoice::PlayBlocking()
{
	HRESULT hr = S_OK;
	
	this->_isplaying = true;
	hr = this->_source_voice->Start(0);

	// Let the sound play
	BOOL isRunning = TRUE;
	while( SUCCEEDED(hr) && isRunning )
	{
		XAUDIO2_VOICE_STATE state;
		this->_source_voice->GetState(&state);
		isRunning = (state.BuffersQueued > 0) != 0;

		// Wait till the escape key is pressed
		if( GetAsyncKeyState(VK_ESCAPE) )
			break;

		Sleep(10);
	}

	// Wait till the escape key is released
	while( GetAsyncKeyState(VK_ESCAPE) )
		Sleep(10);
	this->_isplaying = false;
	return hr;
}

HRESULT FlyItAudioSourceVoice::Stop()
{
	HRESULT hr = S_OK;
	hr = this->_source_voice->Stop(0);
	this->_isplaying = false;
	return hr;
}

bool FlyItAudioSourceVoice::IsPlaying()
{
	return this->_isplaying;
}

/* Buffer information 
 * http://msdn.microsoft.com/en-us/library/microsoft.directx_sdk.xaudio2.xaudio2_buffer%28v=vs.85%29.aspx
 *
 */
XAUDIO2_BUFFER FlyItAudioSourceVoice::GetBuffer()
{
	return this->_buffer;
}

HRESULT FlyItAudioSourceVoice::SetBuffer(XAUDIO2_BUFFER buffer)
{
	HRESULT hr = S_OK;
	this->_buffer = buffer;
	if( FAILED(hr = this->_source_voice->SubmitSourceBuffer(&this->_buffer)) )
	{
		std::wcerr << "Error " << hr << " submitting source buffer." << std::endl;
		this->_source_voice->DestroyVoice();
		SAFE_DELETE_ARRAY(this->_pbWaveData);
		return hr;
	}

	return hr;
}

LPCWSTR FlyItAudioSourceVoice::GetFilePathNative()
{
	return this->_filename;
}

std::wstring FlyItAudioSourceVoice::GetFilePathString()
{
	return this->_filename;
}

#pragma endregion

#pragma region FlyItAudioVoiceCallBack
/*---------------
 * FlyItAudioVoiceCallBack::xyz
 * This is what XAudio2 uses to play a sound. 
 * It controls pitch, volume, starting, stopping, pausing, etc. at a local level.
 *---------------
 */
FlyItAudioVoiceCallBack::FlyItAudioVoiceCallBack()
{
}

FlyItAudioVoiceCallBack::~FlyItAudioVoiceCallBack()
{
}

void FlyItAudioVoiceCallBack::OnBufferEnd(void * pBufferContext)
{
	if ( this->_sourcevoice != NULL )
	{
		this->_sourcevoice->_isplaying = false;
	}
	//std::wcout << "OnBufferEnd(); " << std::endl;	
}

void FlyItAudioVoiceCallBack::OnBufferStart(void * pBufferContext)
{
	if ( this->_sourcevoice != NULL )
	{
		this->_sourcevoice->_isplaying = true;
	}
	//std::wcout << "OnBufferStart(); " << std::endl;	
}

void FlyItAudioVoiceCallBack::OnLoopEnd(void * pBufferContext)
{
	//std::wcout << "OnLoopEnd(); " << std::endl;	
}

void FlyItAudioVoiceCallBack::OnStreamEnd()
{
	//std::wcout << "OnStreamEnd(); " << std::endl;
}

void FlyItAudioVoiceCallBack::OnVoiceError(void * pBufferContext, HRESULT Error)
{
}

void FlyItAudioVoiceCallBack::OnVoiceProcessingPassEnd()
{
}

void FlyItAudioVoiceCallBack::OnVoiceProcessingPassStart(UINT32 SamplesRequired)
{
}



void FlyItAudioVoiceCallBack::AttachSourceVoice(FlyItAudioSourceVoice* sourcevoice)
{
	this->_sourcevoice = sourcevoice;
}

#pragma endregion

//****************
// Microsoft Functions
//***************

//--------------------------------------------------------------------------------------
// Helper function to try to find the location of a media file
//--------------------------------------------------------------------------------------
HRESULT FindMediaFileCch( WCHAR* strDestPath, int cchDest, LPCWSTR strFilename )
{
	bool bFound = false;

	if( NULL == strFilename || strFilename[0] == 0 || NULL == strDestPath || cchDest < 10 )
		return E_INVALIDARG;

	// Get the exe name, and exe path
	WCHAR strExePath[MAX_PATH] = {0};
	WCHAR strExeName[MAX_PATH] = {0};
	WCHAR* strLastSlash = NULL;
	GetModuleFileName( NULL, strExePath, MAX_PATH );
	strExePath[MAX_PATH - 1] = 0;
	strLastSlash = wcsrchr( strExePath, TEXT( '\\' ) );
	if( strLastSlash )
	{
		wcscpy_s( strExeName, MAX_PATH, &strLastSlash[1] );

		// Chop the exe name from the exe path
		*strLastSlash = 0;

		// Chop the .exe from the exe name
		strLastSlash = wcsrchr( strExeName, TEXT( '.' ) );
		if( strLastSlash )
			*strLastSlash = 0;
	}

	wcscpy_s( strDestPath, cchDest, strFilename );
	if( GetFileAttributes( strDestPath ) != 0xFFFFFFFF )
		return S_OK;

	// Search all parent directories starting at .\ and using strFilename as the leaf name
	WCHAR strLeafName[MAX_PATH] = {0};
	wcscpy_s( strLeafName, MAX_PATH, strFilename );

	WCHAR strFullPath[MAX_PATH] = {0};
	WCHAR strFullFileName[MAX_PATH] = {0};
	WCHAR strSearch[MAX_PATH] = {0};
	WCHAR* strFilePart = NULL;

	GetFullPathName( L".", MAX_PATH, strFullPath, &strFilePart );
	if( strFilePart == NULL )
		return E_FAIL;

	while( strFilePart != NULL && *strFilePart != '\0' )
	{
		swprintf_s( strFullFileName, MAX_PATH, L"%s\\%s", strFullPath, strLeafName );
		if( GetFileAttributes( strFullFileName ) != 0xFFFFFFFF )
		{
			wcscpy_s( strDestPath, cchDest, strFullFileName );
			bFound = true;
			break;
		}

		swprintf_s( strFullFileName, MAX_PATH, L"%s\\%s\\%s", strFullPath, strExeName, strLeafName );
		if( GetFileAttributes( strFullFileName ) != 0xFFFFFFFF )
		{
			wcscpy_s( strDestPath, cchDest, strFullFileName );
			bFound = true;
			break;
		}

		swprintf_s( strSearch, MAX_PATH, L"%s\\..", strFullPath );
		GetFullPathName( strSearch, MAX_PATH, strFullPath, &strFilePart );
	}
	if( bFound )
		return S_OK;

	// On failure, return the file as the path but also return an error code
	wcscpy_s( strDestPath, cchDest, strFilename );

	return HRESULT_FROM_WIN32( ERROR_FILE_NOT_FOUND );
}
