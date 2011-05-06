#include "stdafx.h"
#include "SimClass.h"




SimClass::SimClass(void)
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
	delete this;
}

bool SimClass::Simconnect(void)
{
	if ( SUCCEEDED(SimConnect_Open(&hSimConnect, "SimClass SimConnect Program", NULL, 0, 0, 0)) )
	{
		bConnected = 1;
		return true;
	}
	else
	{
		bConnected = 0;
		return false;
	}
	//return  ( SUCCEEDED(SimConnect_Open(&hSimConnect, "Approach Plates SimConnect Program", HWND_DTP, MY_SIMCONNECT_MSG, 0, 0)) );
	//return  ( SUCCEEDED(SimConnect_Open(&hSimConnect, "Approach Plates SimConnect Program", NULL, 0, 0, 0)) );
}

void SimClass::Disconnect(void)
{
	SimConnect_Close(hSimConnect);
}

void SimClass::Init(void)
{
	SimConnect_SubscribeToSystemEvent(hSimConnect, EVENT_SIM, "Sim");
	SimConnect_SubscribeToSystemEvent(hSimConnect, PAUSED_OR_UNPAUSED, "Pause");

	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "Plane Latitude", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "Plane Longitude", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "Indicated Altitude", "feet");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "HEADING INDICATOR", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "ATTITUDE INDICATOR BANK DEGREES", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "ATTITUDE INDICATOR PITCH DEGREES", "degrees");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "AIRSPEED INDICATED", "knots");
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "VERTICAL SPEED", "feet per second");

	// Speed over the ground in knots
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "GPS GROUND SPEED", "Meters per second");       // convert to knots

	// Track angle in degrees True...you can try degrees 1st, but documentation says radians.  Do you know how to test if it's correct?
	SimConnect_AddToDataDefinition(hSimConnect, DEFINTION_POS_DATA, "GPS GROUND TRUE TRACK", "degrees"); // or radians, then convert?


	int interval = 0;		
	SimConnect_RequestDataOnSimObject(hSimConnect, REQUEST_POS_DATA, DEFINTION_POS_DATA,
		SIMCONNECT_SIMOBJECT_TYPE_USER, SIMCONNECT_PERIOD_SECOND,0,0,interval,0);
}
void SimClass::Dispatch(void)
{
	::SimConnect_CallDispatch(hSimConnect, &SimClass::DispatchCallback, this);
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
						//AfxMessageBox("SIMSTART", MB_OK | MB_ICONINFORMATION);
						printf("SIMSTART\n");
					}
					else
					{
						//AfxMessageBox("SIMSTOP", MB_OK | MB_ICONINFORMATION);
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
				printf("Unknown evt->uEventID %d\n",evt->uEventID);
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
					printf("REQUEST_POS_DATA\n");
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

					/*printf("Latitude:\t%2.2f\n",Position_Data.Lat);
					printf("Longitude:\t%2.2f\n",Position_Data.Lon);
					printf("Altitude:\t%2.2f\n",Position_Data.Alt);
					printf("Heading:\t%2.2f\n",Position_Data.Hdg);
					printf("Roll:\t%2.2f\n",Position_Data.Roll);
					printf("Pitch:\t%2.2f\n",Position_Data.Pitch);
					printf("ASI:\t%2.2f\n",Position_Data.ASI);
					printf("VSI:\t%2.2f\n",Position_Data.VSI);*/

					break;
				}
			}
			break;
		}

	case SIMCONNECT_RECV_ID_QUIT:
		{
			bConnected = 0;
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