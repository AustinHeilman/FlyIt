#ifndef _FlyItNMEA_CLASS
#define _FlyItNMEA_CLASS

#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <math.h>
#include <ctime>

#define UTC (0)

class FlyItNMEA
{
public:
	FlyItNMEA(double lat, double lon, double speed, double angle, double altitude);
	~FlyItNMEA(void);

	void SetLatitude(double lat); // Latitude e.g. "4807.038" for 48 deg 07.038' (Positive implies N, negative S)
	void SetLongitude(double lon); // Longitude e.g. "01131.000"  Longitude 11 deg 31.000' (Positive implies E, negative W)
	void SetSpeed(double speed); // Speed over the ground in meters per second (converts to knots)
	void SetAngle(double angle); // 084.4 Track angle in degrees True
	void SetNorthSouth(char which); // 'N' or 'S' - Set when setLatitude() is called
	void SetEastWest(char which); // 'E' or 'W' - Set when SetLongitude() is called
	void SetAltitude(double alt); // Altitude
		
	std::string MakeNMEAString(void); // Returns a std::string for the NMEA command.
	const char* MakeNMEACharArrayString(void); // Returns a character array string for the NMEA command.

	
protected:
	std::string GenerateCheckSum(std::string command);
	double ConvertCoordToNMEA(double coord);
	
	char* _nmea_string;

	double _lat;
	double _lon;
	double _knots;
	double _angle;
	double _altitude;

	char _northsouth;
	char _eastwest;

private:
};

// Used to convert numerics to a string
template<typename T>
std::string toString(T val)
{
	std::stringstream sstr;
	sstr << val;

	return sstr.str();
}

#endif
