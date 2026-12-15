#ifndef _FlyItAudio_CLASS_
#define _FlyItAudio_CLASS_

/* 
 * Documentation for XAudio2:
 * http://msdn.microsoft.com/en-us/library/ee415762%28v=vs.85%29.aspx
 *
 * To-Do:
 *	1. Support enumerating of output/input audio devices easily
 *		http://msdn.microsoft.com/en-us/library/ee415776%28v=vs.85%29.aspx
 *
 *  2. Support larger .WAV files (stream from disk instead of loading the whole file)
 *		http://msdn.microsoft.com/en-us/library/microsoft.directx_sdk.xaudio2.waveformatex%28v=vs.85%29.aspx
 *
 * Lifetime rules:
 *  - Create one FlyItAudioMasterVoice, then any number of FlyItAudioSourceVoice objects.
 *  - Destroy every source voice BEFORE the master voice it was created with.
 *  - Check IsValid() after construction; a voice that failed to load is inert (calls fail safely).
 *  - The classes own native resources and are not copyable.
 */

#include <iostream>
#include <string>
#include <xaudio2.h>
#include "SDKwavefile.h"

//--------------------------------------------------------------------------------------
// Classes
//--------------------------------------------------------------------------------------
class FlyItAudioMasterVoice
{
public:
	FlyItAudioMasterVoice(void);
	~FlyItAudioMasterVoice(void);

	IXAudio2* GetIXAudio2Obj(void);
	IXAudio2MasteringVoice* GetMasteringVoiceObj(void);

	void SetMasterVolume(float volume);
	float GetMasterVolume(void);

	bool IsValid(void) const; // true if the XAudio2 engine and mastering voice were created

protected:
	IXAudio2* _pXAudio2;
	IXAudio2MasteringVoice* _pMasteringVoice;

	UINT32 _flags;
	bool _comInitialized; // true if we must balance CoInitializeEx with CoUninitialize

private:
	// Not copyable (owns COM objects)
	FlyItAudioMasterVoice(const FlyItAudioMasterVoice&);
	FlyItAudioMasterVoice& operator=(const FlyItAudioMasterVoice&);
};

class FlyItAudioSourceVoice;
// http://msdn.microsoft.com/en-us/library/microsoft.directx_sdk.ixaudio2voicecallback.ixaudio2voicecallback%28v=VS.85%29.aspx
class FlyItAudioVoiceCallBack : public IXAudio2VoiceCallback
{
	typedef IXAudio2VoiceCallback base;

public:
	FlyItAudioVoiceCallBack();
	~FlyItAudioVoiceCallBack();

	// Class utility functions
	void AttachSourceVoice(FlyItAudioSourceVoice* sourcevoice);
	
	//Unused methods are stubs
	void STDMETHODCALLTYPE OnBufferEnd(void * pBufferContext);
	void STDMETHODCALLTYPE OnBufferStart(void * pBufferContext);
	void STDMETHODCALLTYPE OnLoopEnd(void * pBufferContext);
	void STDMETHODCALLTYPE OnStreamEnd();
	void STDMETHODCALLTYPE OnVoiceError(void * pBufferContext, HRESULT Error);
	void STDMETHODCALLTYPE OnVoiceProcessingPassEnd();
	void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32 SamplesRequired);

protected:
	FlyItAudioSourceVoice* _sourcevoice;

private:
	// Not copyable
	FlyItAudioVoiceCallBack(const FlyItAudioVoiceCallBack&);
	FlyItAudioVoiceCallBack& operator=(const FlyItAudioVoiceCallBack&);
};

class FlyItAudioSourceVoice
{
	friend class FlyItAudioVoiceCallBack;

public:
	FlyItAudioSourceVoice(FlyItAudioMasterVoice* mastervoice_obj, LPCWSTR file_name);
	~FlyItAudioSourceVoice();

	IXAudio2SourceVoice* GetSourceVoice(void);
	void ReloadAudio(); // Reload the sound file after playing
	
	void SetVolume(float volume);
	float GetVolume(void);
	void SetPitch(float pitch);
	float GetPitch();

	void SetNumLoops(UINT32 value);
	UINT32 GetNumLoops();

	void SetLooping(bool value);
	bool GetLooping();

	bool IsValid(void) const; // true if the sound file was loaded and the voice created

	HRESULT Play();
	HRESULT PlayBlocking();
	HRESULT Stop();

	bool IsPlaying();
		
	XAUDIO2_BUFFER GetBuffer();
	HRESULT SetBuffer(XAUDIO2_BUFFER buffer);

	LPCWSTR GetFilePathNative();
	std::wstring GetFilePathString();

protected:
	HRESULT InitializeClass();

protected:
	FlyItAudioMasterVoice* _mastervoice_obj; // Pointer to master voice class (not owned)
	IXAudio2SourceVoice* _source_voice; // Pointer to direct X source voice (destroyed in destructor)
	std::wstring _filename; // Filename being played (copied, so the caller's string may go away)

	// Handled by InitializeClass()
	CWaveFile _wav; // Wave file handler
	WAVEFORMATEX* _pwfx; // Format of the wav file
	DWORD _cbWaveSize; // how many bytes and samples are in the wave
	BYTE* _pbWaveData; // Byte sample of the file
	XAUDIO2_BUFFER _buffer; // http://msdn.microsoft.com/en-us/library/microsoft.directx_sdk.xaudio2.xaudio2_buffer%28v=vs.85%29.aspx

	// Class properties
	volatile bool _isplaying; // written from the XAudio2 callback thread

	FlyItAudioVoiceCallBack _callback;

private:
	// Not copyable (owns the wave data and an XAudio2 voice)
	FlyItAudioSourceVoice(const FlyItAudioSourceVoice&);
	FlyItAudioSourceVoice& operator=(const FlyItAudioSourceVoice&);
};

// Convert a narrow (ANSI code page) string to a wide string.
std::wstring s2ws(const std::string& s);

HRESULT FindMediaFileCch( WCHAR* strDestPath, int cchDest, LPCWSTR strFilename );

#endif //_FlyItAudio_CLASS_
