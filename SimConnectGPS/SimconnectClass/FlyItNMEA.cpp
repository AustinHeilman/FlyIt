#include "stdafx.h"
#include "FlyItNMEA.h"

#include <cmath>
#include <cstdio>
#include <ctime>

/*
	Sites for NMEA information:
	http://www.gpsinformation.org/dale/nmea.htm#GSA
	http://www.teletype.com/pages/support/Documentation/RMC_log_info.htm

*/

namespace
{
	// Formats a value with a fixed number of decimals, zero padded to a minimum total width.
	std::string FormatFixed(double value, int width, int decimals)
	{
		char buffer[64];
		_snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "%0*.*f", width, decimals, value);
		return std::string(buffer);
	}
}

FlyItNMEA::FlyItNMEA(double lat, double lon, double speed, double angle, double altitude)
	: _lat(0.0), _lon(0.0), _knots(0.0), _angle(0.0), _altitude(0.0), _northsouth('N'), _eastwest('E')
{
	SetLatitude(lat);
	SetLongitude(lon);
	SetAngle(angle);
	SetSpeed(speed);
	SetAltitude(altitude);
}

FlyItNMEA::~FlyItNMEA()
{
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
	// The GPS wants degrees (not radians).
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
	// Flight sim sends feet above sea level.
	// The GPS format wants meters above sea level.
	this->_altitude = (altitude * 0.3048);
}

std::string FlyItNMEA::MakeNMEAString(void)
{
	// NMEA wants ddmm.mmmm for latitude and dddmm.mmmm for longitude, zero padded.
	std::string lat = FormatFixed(this->_lat, 9, 4);
	std::string lon = FormatFixed(this->_lon, 10, 4);
	std::string knots = FormatFixed(this->_knots, 1, 2);
	std::string angle = FormatFixed(this->_angle, 1, 1);
	std::string alt = FormatFixed(this->_altitude, 1, 1);

	// Let the GPS know what the local system time is (UTC).
	// To-do: Maybe make it use the time in FlightSim to feel more simulatorish?
	struct tm newtime;
	__int64 ltime;
	_time64(&ltime);
	_gmtime64_s(&newtime, &ltime);

	char buffer[32];
	_snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "%02d%02d%02d.00", newtime.tm_hour, newtime.tm_min, newtime.tm_sec);
	std::string utctime = buffer;
	_snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "%02d%02d%02d", newtime.tm_mday, newtime.tm_mon + 1, newtime.tm_year % 100);
	std::string utcdate = buffer;

	const std::string northsouth(1, this->_northsouth);
	const std::string eastwest(1, this->_eastwest);

	// These convince the GPS it has satellites talking to it
	std::string gpgga = "$GPGGA,"+utctime+","+lat+","+northsouth+","+lon+","+eastwest+",1,04,1.0,"+alt+",M,,,,0000";
	gpgga += GenerateCheckSum(gpgga)+"\r\n";

	std::string gpgll = "$GPGLL,"+lat+","+northsouth+","+lon+","+eastwest+","+utctime+",A";
	gpgll += GenerateCheckSum(gpgll)+"\r\n";

	std::string gpgsa = "$GPGSA,A,3,01,20,19,13,,,,,,,,,1.0,1.0,1.0";
	gpgsa += GenerateCheckSum(gpgsa)+"\r\n";

	// GPRMC Position data
	std::string gprmc = "$GPRMC,"+utctime+",A,"+lat+","+northsouth+","+lon+","+eastwest+","+knots+","+angle+","+utcdate+",,";
	gprmc += GenerateCheckSum(gprmc)+"\r\n";
	
	//Combine all the commands 
	return gpgga+gpgll+gpgsa+gprmc;
}

const char* FlyItNMEA::MakeNMEACharArrayString(void)
{
	this->_nmea_string = MakeNMEAString();
	return this->_nmea_string.c_str();
}

std::string FlyItNMEA::GenerateCheckSum(const std::string& command)
{
	// Example: $GPRMC,092204.999,A,4250.5589,S,14718.5084,E,0.00,89.68,211200,,*25\r\n
	// The checksum is the XOR of every character between the '$' and the '*',
	// written as two uppercase hex digits after the asterisk.
	unsigned char checksum = 0;
	
	for ( std::string::const_iterator iter = command.begin(); iter != command.end(); ++iter )
	{
		if ( *iter == '$' )
			continue; // Skip the dollar sign
		if ( *iter == '*' )
			break; // Stop before the asterisk

		checksum ^= static_cast<unsigned char>(*iter);
	}

	char buffer[8];
	_snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "*%02X", checksum);
	return std::string(buffer);
}

double FlyItNMEA::ConvertCoordToNMEA(double coord)
{
	// SimConnect gives the coordinate in decimal-degrees.
	// Convert to degrees + decimal-minutes, packed as dddmm.mmmm. The sign is
	// carried separately by N/S and E/W, so only the magnitude is used here.
	double magnitude = std::fabs(coord);
	int degrees = static_cast<int>(magnitude);

	// Round the minutes to the 4 decimals we print, so 59.99996 can't print as "60.0000".
	double minutes = std::floor((magnitude - degrees) * 60.0 * 10000.0 + 0.5) / 10000.0;
	if ( minutes >= 60.0 )
	{
		minutes -= 60.0;
		++degrees;
	}

	return 100.0 * degrees + minutes;
}
