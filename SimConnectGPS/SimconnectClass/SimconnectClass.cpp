// SimconnectClass - reads the aircraft position from FSX via SimConnect and sends it
// to a GPS (e.g. a Garmin handheld) over a serial port as NMEA sentences.
//
// Usage: SimconnectClass [com-port-number]     (default: 2, i.e. COM2)

#include "stdafx.h"
#include "SimClass.h"
#include "serialport.h"
#include "FlyItNMEA.h"

#include <iostream>
#include <string.h>

static const int  kDefaultComPort   = 2;
static const int  kBaudRate         = 4800;   // NMEA 0183 standard speed
static const DWORD kSendIntervalMs  = 1000;   // send a position once per second

int _tmain(int argc, _TCHAR* argv[])
{
	int comPort = ( argc > 1 ) ? _ttoi(argv[1]) : kDefaultComPort;
	if ( comPort <= 0 )
	{
		std::cerr << "Invalid COM port number." << std::endl;
		return 1;
	}

	CSerialPort port;
	try
	{
		port.Open(comPort, kBaudRate, CSerialPort::NoParity, 8, CSerialPort::OneStopBit, CSerialPort::XonXoffFlowControl);
		port.Setup(10000, 10000); // in/out buffer sizes
		port.Set0WriteTimeout();
		port.Set0ReadTimeout();
	}
	catch (...)
	{
		std::cerr << "Could not open COM" << comPort << "." << std::endl;
		return 2;
	}

	SimClass sim; // disconnects itself when it goes out of scope
	if ( !sim.Simconnect() )
	{
		std::cerr << "Could not connect to Flight Simulator. Is it running?" << std::endl;
		return 3;
	}

	std::cout << "Connected to Flight Simulator. Sending NMEA to COM" << comPort << "." << std::endl;
	sim.Init();

	DWORD lastSent = GetTickCount() - kSendIntervalMs; // send the first position right away

	// while we're still connected to Flight Sim
	while ( sim.IsConnected() )
	{
		// Get Messages
		sim.Dispatch();
		Sleep(10);

		// Unsigned subtraction keeps this correct when the tick count wraps around.
		DWORD now = GetTickCount();
		if ( now - lastSent >= kSendIntervalMs )
		{
			lastSent = now;

			FlyItNMEA nmea(sim.Get_Lat(), sim.Get_Lon(), sim.Get_GPSGround(), sim.Get_GPSGroundTrack(), sim.Get_Alt());
			const char* pos = nmea.MakeNMEACharArrayString();
			std::cout << "Pos:\n " << pos;

			try
			{
				port.Write(pos, static_cast<DWORD>(strlen(pos)));
			}
			catch (...)
			{
				std::cerr << "Write to COM" << comPort << " failed." << std::endl;
			}
		}
	}

	std::cout << "Flight Simulator closed. Exiting." << std::endl;
	return 0;
}
