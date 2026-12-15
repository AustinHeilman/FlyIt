#ifndef _FlyItNMEA_CLASS
#define _FlyItNMEA_CLASS

#include <string>

// Builds the NMEA 0183 sentences (GPGGA, GPGLL, GPGSA, GPRMC) that make a GPS
// receiver think it is talking to satellites, from a simulated position.
class FlyItNMEA
{
public:
	FlyItNMEA(double lat = 0.0, double lon = 0.0, double speed = 0.0, double angle = 0.0, double altitude = 0.0);
	~FlyItNMEA(void);

	void SetLatitude(double lat); // Decimal degrees (positive implies N, negative S). Stored as NMEA ddmm.mmmm
	void SetLongitude(double lon); // Decimal degrees (positive implies E, negative W). Stored as NMEA dddmm.mmmm
	void SetSpeed(double speed); // Speed over the ground in meters per second (converts to knots)
	void SetAngle(double angle); // Track angle in degrees True, e.g. 84.4
	void SetNorthSouth(char which); // 'N' or 'S' - Set when SetLatitude() is called
	void SetEastWest(char which); // 'E' or 'W' - Set when SetLongitude() is called
	void SetAltitude(double alt); // Altitude in feet (converted to meters)
		
	std::string MakeNMEAString(void); // Returns the NMEA sentences as a std::string.

	// Returns the NMEA sentences as a C string. The pointer belongs to this object and
	// stays valid until the next call to this function or until the object is destroyed.
	const char* MakeNMEACharArrayString(void);

protected:
	std::string GenerateCheckSum(const std::string& command);
	double ConvertCoordToNMEA(double coord);
	
	std::string _nmea_string; // Backing storage for MakeNMEACharArrayString()

	double _lat;
	double _lon;
	double _knots;
	double _angle;
	double _altitude;

	char _northsouth;
	char _eastwest;

private:
};

#endif
