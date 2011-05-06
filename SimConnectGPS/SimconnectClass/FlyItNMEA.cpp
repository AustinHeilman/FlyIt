#include "stdafx.h";
#include "FlyItNMEA.h"

/*
	Sites for NMEA information:
	http://www.gpsinformation.org/dale/nmea.htm#GSA
	http://www.teletype.com/pages/support/Documentation/RMC_log_info.htm

*/

FlyItNMEA::FlyItNMEA(double lat=0.0, double lon=0.0, double speed=0.0, double angle=0.0, double altitude=0.0)
{
	SetLatitude(lat);
	SetLongitude(lon);
	SetAngle(angle);
	SetSpeed(speed);
	SetAltitude(altitude);

	this->_nmea_string = NULL;
}

FlyItNMEA::~FlyItNMEA()
{
	if ( this->_nmea_string != NULL )
		delete[] _nmea_string;
}

void FlyItNMEA::SetLatitude(double lat)
{
	this->_lat = ConvertCoordToNMEA(lat);
	if ( lat < 0 )
		SetNorthSouth('S');
	else
		SetNorthSouth('N');
}

void FlyItNMEA::SetLongitude(double lon)
{
	this->_lon = ConvertCoordToNMEA(lon);
	if ( lon < 0 )
		SetEastWest('W');
	else
		SetEastWest('E');
}

void FlyItNMEA::SetSpeed(double speed)
{
	// Convert meters per second to knots.
	this->_knots = speed * 1.94384449244;
}

void FlyItNMEA::SetAngle(double angle)
{
	// Bobby was correct on it wanting degrees.
	this->_angle = angle;
}

void FlyItNMEA::SetNorthSouth(char which)
{
	if ( which == 'N' || which == 'S' )
		this->_northsouth = which;
}

void FlyItNMEA::SetEastWest(char which)
{
	if ( which == 'E' || which == 'W' )
		this->_eastwest = which;
}

void FlyItNMEA::SetAltitude(double altitude)
{
	// Flight sim seems to be sending feet above sea level.
	// The GPS format wants meters above sea level.
	this->_altitude = (altitude * 0.3048);
}

std::string FlyItNMEA::MakeNMEAString(void)
{
	std::string lat = toString(this->_lat);
	std::string lon = toString(this->_lon);
	std::string knots = toString(this->_knots);
	std::string angle = toString(this->_angle);
	std::string alt = toString(this->_altitude);

	// Let the GPS know what the local system time is.
	// To-do: Maybe make it use the time in FlightSim to feel more simulatorish?
	struct tm newtime;
	__int64 ltime;
	_time64(&ltime);
	_gmtime64_s(&newtime, &ltime);
	std::string utctime = toString(newtime.tm_hour)+toString(newtime.tm_min)+toString(newtime.tm_sec)+".00";

	// These convince the GPS it has satellites talking to it
	std::string gpgga = "$GPGGA,"+utctime+","+lat+","+this->_northsouth+","+lon+","+this->_eastwest+",1,04,0.1,"+alt+",M,,,,0000";
	gpgga += GenerateCheckSum(gpgga)+"\r\n";

	std::string gpgll = "$GPGLL,"+lat+","+this->_northsouth+","+lon+","+this->_eastwest+","+utctime+",A";
	gpgll += GenerateCheckSum(gpgll)+"\r\n";

	std::string gpgsa = "$GPGSA,A,3,01,20,19,13,,,,,,,,,40.4,24.4,32.2*0A\r\n";

	// GPRMC Position data
	std::string gprmc = "$GPRMC,092204.999,A,"+lat+","+this->_northsouth+","+lon+","+this->_eastwest+","+knots+","+angle+","+utctime+",,";
	gprmc += GenerateCheckSum(gprmc)+"\r\n";
	
	//Combine all the commands 
	return gpgga+gpgll+gpgsa+gprmc;
}

const char* FlyItNMEA::MakeNMEACharArrayString(void)
{
	if ( _nmea_string != NULL )
		delete[] _nmea_string;

	std::string pos = MakeNMEAString();
	_nmea_string = new char[pos.length()+1];
	//strcpy(_nmea_string, pos.c_str());	
	strcpy_s(_nmea_string, pos.length()+1, pos.c_str());

	return _nmea_string;
}

std::string FlyItNMEA::GenerateCheckSum(std::string command)
{
	// Example: $GPRMC,092204.999,A,4250.5589,S,14718.5084,E,0.00,89.68,211200,,*25\r\n
	// Adds what comes after the asterisk * 
	// Loop through all characters to get a checksum

	// Not a lot of error checking here... oh well!
	int checksum = 0;
	
	for ( std::string::iterator iter = command.begin(); iter != command.end(); iter++ )
	{
		if ( *iter == '$' )
		{
			// Skip the dollar sign
			continue;
		}
		else if ( *iter == '*' )
		{
			// Stop processing before the little star doodad
			break;
		}
		else
		{
			// XOR! YAY
			checksum ^= *iter;
		}
	}

	char buffer[4];
	_itoa_s(checksum, buffer, 16); // Convert to base 16
	return std::string("*")+std::string(buffer);
}

double FlyItNMEA::ConvertCoordToNMEA(double coord)
{
	// SimConnect gives the coordinate in decimal-degrees.
	// First convert to Degrees decimal-minutes
	int D = int(coord); // Degrees
	double m = (coord-D) * 60; // Minutes
	
	// Then convert to NMEA format
	int A = 100 * abs(D);
	double nmea = A + abs(m);

	return nmea;
}
