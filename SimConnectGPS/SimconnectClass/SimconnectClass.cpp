#include "stdafx.h"
#include "SimClass.h"
#include "serialport.h"
#include "FlyItNMEA.h"

#include <iostream>
#include <sstream>
#include <string>
#include <math.h>

SimClass* MySim;
CSerialPort port;

template<typename T>
std::string toString(T val);

int _tmain(int argc, _TCHAR* argv[])
{
	printf("Hello Austin\n");
	
	MySim = new SimClass();

	port.Open(2, 4800, CSerialPort::NoParity, 8, CSerialPort::OneStopBit, CSerialPort::XonXoffFlowControl);
	HANDLE hPort = port.Detach();
	port.Attach(hPort);
	DWORD dwModemStatus;
	port.GetModemStatus(dwModemStatus);

	DCB dcb;
	port.GetState(dcb);

	dcb.BaudRate = 4800;
	port.SetState(dcb);	

	DWORD dwErrors;					  
	port.ClearError(dwErrors);

	port.SetBreak();
	port.ClearBreak();

	COMSTAT stat;
	port.GetStatus(stat);

	DWORD dwBytesWaiting = port.BytesWaiting();
	dwBytesWaiting;

	COMMTIMEOUTS timeouts;
	port.GetTimeouts(timeouts);

	port.Setup(10000, 10000);

	port.Set0WriteTimeout();
	port.Set0ReadTimeout();

	if (MySim->Simconnect())
	{
		printf("We are Simconnected\n");
		MySim->Init();

		int tick = 0;
		// while we're still Connected to Flight Sim
		while( MySim->IsConnected() )
		{
			// Get Messages
			MySim->Dispatch();
			Sleep(1); // 1 millisecond
			
			++tick;
			if ( tick >= 500 ) // 1 second
			{
				tick = 0;
					
				FlyItNMEA nmea(MySim->Get_Lat(), MySim->Get_Lon(), MySim->Get_GPSGround(), MySim->Get_GPSGroundTrack(), MySim->Get_Alt());
				const char* pos = nmea.MakeNMEACharArrayString();
				std::cout << "Pos:\n " << pos;
				port.Write(pos, static_cast<DWORD>(strlen(pos)));
			}
		}

		MySim->Disconnect();
	}

	
	return 0;
}
