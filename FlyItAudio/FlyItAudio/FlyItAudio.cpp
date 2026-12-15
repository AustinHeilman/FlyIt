#include "FlyItAudio.h"
#include <Windows.h>
#include <string.h>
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

// Convert a narrow (ANSI code page) string to a wide string.
std::wstring s2ws(const std::string& s)
{
	if ( s.empty() )
		return std::wstring();

	int len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.length(), NULL, 0);
	if ( len <= 0 )
		return std::wstring();

	std::wstring r(len, L'\0');
	MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.length(), &r[0], len);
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
	: _pXAudio2(NULL), _pMasteringVoice(NULL), _flags(0), _comInitialized(false)
{
	// S_FALSE (already initialized on this thread) still needs a matching CoUninitialize.
	// RPC_E_CHANGED_MODE is a failure and must NOT be balanced.
	_comInitialized = SUCCEEDED(CoInitializeEx(NULL, COINIT_MULTITHREADED));

	HRESULT hr;
	if ( FAILED(hr = XAudio2Create(&this->_pXAudio2, this->_flags)) )
	{
		std::wcerr << L"FlyItAudioMasterVoice - Failed to init XAudio 2 engine. " << hr << std::endl;
		this->_pXAudio2 = NULL;
		return;
	}

	// The mastering voice encapsulates an audio device, and is the ultimate destination for all audio that passes through an audio graph.
	if ( FAILED(hr = _pXAudio2->CreateMasteringVoice(&this->_pMasteringVoice)) )
	{
		std::wcerr << L"FlyItAudioMasterVoice - Failed to create mastering voice. " << hr << std::endl;
		this->_pMasteringVoice = NULL;
		SAFE_RELEASE(this->_pXAudio2);
	}
}

FlyItAudioMasterVoice::~FlyItAudioMasterVoice()
{
	if ( this->_pMasteringVoice != NULL )
	{
		this->_pMasteringVoice->DestroyVoice();
		this->_pMasteringVoice = NULL;
	}

	SAFE_RELEASE(this->_pXAudio2);

	if ( this->_comInitialized )
		CoUninitialize();
}

bool FlyItAudioMasterVoice::IsValid() const
{
	return this->_pXAudio2 != NULL && this->_pMasteringVoice != NULL;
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
		std::wcerr << "FlyItAudioMasterVoice::SetMasterVolume - Error - mastering voice is null." << std::endl;
		return;
	}

	this->_pMasteringVoice->SetVolume(volume);
}

float FlyItAudioMasterVoice::GetMasterVolume()
{
	if ( this->_pMasteringVoice == NULL )
	{
		std::wcerr << "FlyItAudioMasterVoice::GetMasterVolume - Error - mastering voice is null." << std::endl;
		return 0;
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
	: _mastervoice_obj(mastervoice_obj),
	  _source_voice(NULL),
	  _filename(file_name != NULL ? file_name : L""),
	  _pwfx(NULL),
	  _cbWaveSize(0),
	  _pbWaveData(NULL),
	  _isplaying(false)
{
	memset(&this->_buffer, 0, sizeof(this->_buffer));

	// On failure everything is released again and IsValid() returns false.
	InitializeClass();
}

FlyItAudioSourceVoice::~FlyItAudioSourceVoice()
{
	// Destroying the voice stops callbacks, so do it before freeing the data it plays.
	if ( this->_source_voice != NULL )
	{
		this->_source_voice->DestroyVoice();
		this->_source_voice = NULL;
	}
	SAFE_DELETE_ARRAY(this->_pbWaveData);
}

bool FlyItAudioSourceVoice::IsValid() const
{
	return this->_source_voice != NULL;
}

IXAudio2SourceVoice* FlyItAudioSourceVoice::GetSourceVoice(void)
{
	return this->_source_voice;
}

HRESULT FlyItAudioSourceVoice::InitializeClass()
{
	HRESULT hr = S_OK;

	// Check the master voice first, before doing any work or allocating anything.
	if ( this->_mastervoice_obj == NULL )
	{
		std::wcerr << L"FlyItAudioSourceVoice::InitializeClass() - Error - mastervoice object is null." << std::endl;
		return E_POINTER;
	}
	IXAudio2* pXaudio2 = this->_mastervoice_obj->GetIXAudio2Obj();
	if ( pXaudio2 == NULL )
	{
		std::wcerr << L"FlyItAudioSourceVoice::InitializeClass() - Error - mastervoice object's IXAudio2 property is null." << std::endl;
		return E_POINTER;
	}

	//
	// Locate the wave file
	//
	WCHAR strFilePath[MAX_PATH];
	if( FAILED(hr = FindMediaFileCch(strFilePath, MAX_PATH, this->_filename.c_str())) )
	{
		std::wcerr << L"Failed to find media file: " << this->_filename << std::endl;
		return hr;
	}
	
	//
	// Read in the wave file
	//
	if( FAILED(hr = this->_wav.Open(strFilePath, NULL, WAVEFILE_READ)) )
	{
		std::wcerr << L"Failed reading WAV file: " << hr << L" " << this->_filename << std::endl;
		return hr;
	}
	
	// Get format of wave file
	this->_pwfx = this->_wav.GetFormat();

	// Calculate how many bytes and samples are in the wave
	this->_cbWaveSize = this->_wav.GetSize();

	// Read the sample data into memory. Freed in the destructor (or below on failure).
	this->_pbWaveData = new BYTE[this->_cbWaveSize];

	if( FAILED(hr = this->_wav.Read( this->_pbWaveData, this->_cbWaveSize, &this->_cbWaveSize)) )
	{
		std::wcerr << L"Failed to read WAV data: " << hr << std::endl;
		SAFE_DELETE_ARRAY( this->_pbWaveData );
		return hr;
	}

	this->_callback.AttachSourceVoice(this);

	if( FAILED(hr = pXaudio2->CreateSourceVoice( &this->_source_voice, this->_pwfx, 0, 50.0F, &this->_callback, NULL, NULL)) )
	{
		std::wcerr << L"Error " << hr << L" creating source voice." << std::endl;
		this->_source_voice = NULL;
		SAFE_DELETE_ARRAY( this->_pbWaveData );
		return hr;
	}

	// Submit the wave sample data using an XAUDIO2_BUFFER structure
	XAUDIO2_BUFFER buffer = {0};
	buffer.pAudioData = this->_pbWaveData;
	buffer.Flags = XAUDIO2_END_OF_STREAM;  // tell the source voice not to expect any data after this buffer
	buffer.AudioBytes = this->_cbWaveSize;
	
	return this->SetBuffer(buffer);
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
		std::wcerr << "FlyItAudioSourceVoice::SetVolume - Error - source voice is null." << std::endl;
		return;
	}
	this->_source_voice->SetVolume(volume);
}

float FlyItAudioSourceVoice::GetVolume()
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::GetVolume - Error - source voice is null." << std::endl;
		return 0;
	}

	float volume = 0;
	this->_source_voice->GetVolume(&volume);
	return volume;
}

void FlyItAudioSourceVoice::SetPitch(float pitch)
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::SetPitch - Error - source voice is null." << std::endl;
		return;
	}
	this->_source_voice->SetFrequencyRatio(pitch);
}

float FlyItAudioSourceVoice::GetPitch()
{
	if ( this->_source_voice == NULL )
	{
		std::wcerr << "FlyItAudioSourceVoice::GetPitch - Error - source voice is null." << std::endl;
		return 0;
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
	if ( this->_source_voice == NULL )
		return E_POINTER;

	HRESULT hr = this->_source_voice->Start(0);
	if ( SUCCEEDED(hr) )
		this->_isplaying = true;
	return hr;
}

HRESULT FlyItAudioSourceVoice::PlayBlocking()
{
	if ( this->_source_voice == NULL )
		return E_POINTER;

	this->_isplaying = true;
	HRESULT hr = this->_source_voice->Start(0);

	// Let the sound play. (Pressing Escape, even in another window, ends playback early.)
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
	if ( this->_source_voice == NULL )
		return E_POINTER;

	HRESULT hr = this->_source_voice->Stop(0);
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
	if ( this->_source_voice == NULL )
		return E_POINTER;

	// Replace whatever is queued so changing loop settings doesn't queue the sound twice.
	this->_source_voice->FlushSourceBuffers();

	this->_buffer = buffer;
	HRESULT hr = this->_source_voice->SubmitSourceBuffer(&this->_buffer);
	if( FAILED(hr) )
	{
		std::wcerr << L"Error " << hr << L" submitting source buffer." << std::endl;
	}

	return hr;
}

LPCWSTR FlyItAudioSourceVoice::GetFilePathNative()
{
	return this->_filename.c_str();
}

std::wstring FlyItAudioSourceVoice::GetFilePathString()
{
	return this->_filename;
}

#pragma endregion

#pragma region FlyItAudioVoiceCallBack
/*---------------
 * FlyItAudioVoiceCallBack::xyz
 * XAudio2 calls these from its own thread; we only use them to keep
 * the owning source voice's "is playing" flag up to date.
 *---------------
 */
FlyItAudioVoiceCallBack::FlyItAudioVoiceCallBack()
	: _sourcevoice(NULL)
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
