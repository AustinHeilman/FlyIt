#ifndef SIMCLASS_H
#define SIMCLASS_H

#pragma once


#include "SimConnect.h"


class SimClass
{
public:
	SimClass();
	~SimClass();

	bool Simconnect(void);
	void Init(void);
	void Disconnect(void);

	bool   IsConnected(void);
	double Get_Lat(void);
	double Get_Lon(void);
	double Get_Alt(void);
	double Get_Hdg(void);
	double Get_Roll(void);
	double Get_Pitch(void);
	double Get_ASI(void);
	double Get_VSI(void);
	
	double Get_GPSGround(void);
	double Get_GPSGroundTrack(void);
	double Get_MagVar(void);

	void Dispatch(void);
	static void CALLBACK DispatchCallback(SIMCONNECT_RECV* pData, DWORD cbData, void *pContext);
	void Process(SIMCONNECT_RECV* pData, DWORD cbData);

private:
	// Owns a SimConnect handle, so it must not be copied.
	SimClass(const SimClass&);
	SimClass& operator=(const SimClass&);

	HANDLE  hSimConnect;

	bool bConnected;

	struct Struct_Position_Data 
       { 
              double  Lat;
              double Lon;
              double Alt;
              double Hdg;
              double Roll;
              double Pitch;
              double ASI;
              double VSI;
              double GPS_Ground;
              double GPS_Ground_Track;
              double MagVar;
       };

	Struct_Position_Data Position_Data;	

	enum SIM_EVENTS
	{
		EVENT_NONE,EVENT_SIM,PAUSED_OR_UNPAUSED,DEFINITION_POS_DATA, 

		REQUEST_POS_DATA,
	};
	
};


#endif // SIMCLASS_H
