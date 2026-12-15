#include "stdafx.h"
#include "SimClass.h"


SimClass::SimClass(void)
	: hSimConnect(NULL), bConnected(false)
{
	Position_Data.Lat = 0;
	Position_Data.Lon = 0;
	Position_Data.Alt = 0;
	Position_Data.Hdg = 0;
	Position_Data.Roll = 0;
	Position_Data.Pitch = 0;
	Position_Data.ASI = 0;
	Position_Data.VSI = 0;
	Position_Data.GPS_Ground = 0;
	Position_Data.GPS_Ground_Track = 0;
	Position_Data.MagVar = 0;
}


SimClass::~SimClass(void)
{
	Disconnect();
}

bool SimClass::Simconnect(void)
{
	Disconnect(); // don't leak a previous connection if called twice

	if ( SUCCEEDED(SimConnect_Open(&hSimConnect, "SimClass SimConnect Program", NULL, 0, 0, 0)) )
	{
		bConnected = true;
		return true;
	}

	hSimConnect = NULL;
	bConnected = false;
	return false;
}

void SimClass::Disconnect(void)
{
	if ( hSimConnect != NULL )
	{
		SimConnect_Close(hSimConnect);
		hSimConnect = NULL;
	}
	bConnected = false;
}

void SimClass::Init(void)
{
	if ( hSimConnect == NULL )
		return;

	SimConnect_SubscribeToSystemEvent(hSimConnect, EVENT_SIM, "Sim");
	SimConnect_SubscribeToSystemEvent(hSimConnect, PAUSED_OR_UNPAUSED, "Pause");

	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "Plane Latitude", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "Plane Longitude", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "Indicated Altitude", "feet");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "HEADING INDICATOR", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "ATTITUDE INDICATOR BANK DEGREES", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "ATTITUDE INDICATOR PITCH DEGREES", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "AIRSPEED INDICATED", "knots");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "VERTICAL SPEED", "feet per second");

	// Speed over the ground in knots
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "GPS GROUND SPEED", "Meters per second");       // convert to knots

	// Track angle in degrees True...you can try degrees 1st, but documentation says radians.  Do you know how to test if it's correct?
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "GPS GROUND TRUE TRACK", "degrees"); // or radians, then convert?

	// Magnetic variation. Every field of Struct_Position_Data needs a definition here, in the
	// same order, or SimConnect hands back fewer bytes than the struct and the last field is garbage.
	SimConnect_AddToDataDefinition(hSimConnect, DEFINITION_POS_DATA, "MAGVAR", "degrees");


	SimConnect_RequestDataOnSimObject(hSimConnect, REQUEST_POS_DATA, DEFINITION_POS_DATA,
		SIMCONNECT_SIMOBJECT_TYPE_USER, SIMCONNECT_PERIOD_SECOND, 0, 0, 0, 0);
}
void SimClass::Dispatch(void)
{
	if ( hSimConnect == NULL )
		return;

	// A failed dispatch means the connection is gone (e.g. FSX was closed).
	if ( FAILED(::SimConnect_CallDispatch(hSimConnect, &SimClass::DispatchCallback, this)) )
		bConnected = false;
}

void SimClass::DispatchCallback(SIMCONNECT_RECV* pData, DWORD cbData, void *pContext)
{
	SimClass *pThis = reinterpret_cast<SimClass*>(pContext);
	pThis->Process(pData, cbData);
}

void SimClass::Process(SIMCONNECT_RECV* pData, DWORD cbData)
{
	switch(pData->dwID)
	{
	case SIMCONNECT_RECV_ID_EVENT:
		{

			SIMCONNECT_RECV_EVENT *evt = (SIMCONNECT_RECV_EVENT*)pData;

			switch(evt->uEventID)
			{
			case EVENT_SIM:
				{
					if (evt->dwData == 1)
					{
						printf("SIMSTART\n");
					}
					else
					{
						printf("SIMSTOP\n");
					}
					break;
				}

				case PAUSED_OR_UNPAUSED:
				{
					if (evt->dwData == 1)
					{
						printf("PAUSED\n");
					}
					else
					{
						printf("UNPAUSED\n");
					}

					break;
				}

			default:
				printf("Unknown evt->uEventID %lu\n",(unsigned long)evt->uEventID);
				break;
			}
			break;
		}

	case SIMCONNECT_RECV_ID_SIMOBJECT_DATA:
		{
			SIMCONNECT_RECV_SIMOBJECT_DATA *pObjData = (SIMCONNECT_RECV_SIMOBJECT_DATA*)pData;

			switch(pObjData->dwRequestID)
			{

			case REQUEST_POS_DATA:
				{
					Struct_Position_Data *pS = (Struct_Position_Data*)&pObjData->dwData;
					Position_Data.Lat = pS->Lat;
					Position_Data.Lon = pS->Lon;
					Position_Data.Alt = pS->Alt;
					Position_Data.Hdg = pS->Hdg;
					Position_Data.Roll = pS->Roll;	// negative is bank right
					Position_Data.Pitch = pS->Pitch;	// negative is pitch up
					Position_Data.ASI = pS->ASI;
					Position_Data.VSI = pS->VSI * 60;	// feet per sec -> feet per min
					Position_Data.GPS_Ground = pS->GPS_Ground;
					Position_Data.GPS_Ground_Track = pS->GPS_Ground_Track;
					Position_Data.MagVar = pS->MagVar;
					break;
				}
			}
			break;
		}

	case SIMCONNECT_RECV_ID_QUIT:
		{
			bConnected = false;
			break;
		}
	}
}

double SimClass::Get_Lat(void)
{
	return Position_Data.Lat;
}

double SimClass::Get_Lon(void)
{
	return Position_Data.Lon;
}

double SimClass::Get_Alt(void)
{
	return Position_Data.Alt;
}

double SimClass::Get_Hdg(void)
{
	return Position_Data.Hdg;
}

double SimClass::Get_Roll(void)
{
	return Position_Data.Roll;
}

double SimClass::Get_Pitch(void)
{
	return Position_Data.Pitch;
}

double SimClass::Get_ASI(void)
{
	return Position_Data.ASI;
}

double SimClass::Get_VSI(void)
{
	return Position_Data.VSI;
}

double SimClass::Get_GPSGround(void)
{
	return Position_Data.GPS_Ground;
}

double SimClass::Get_GPSGroundTrack(void)
{
	return Position_Data.GPS_Ground_Track;
}

double SimClass::Get_MagVar(void)
{
	return Position_Data.MagVar;
}

bool SimClass::IsConnected(void)
{
	return bConnected;
}