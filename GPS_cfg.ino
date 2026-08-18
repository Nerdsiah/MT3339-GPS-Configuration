#include <NMEAGPS.h>

#define GPS_PORT Serial1
#define DEFAULT_GPS_BAUDRATE 9600

static NMEAGPS gps;
static gps_fix  gpsFix;

// GPS CONFIGURATION COMMANDS

/** @brief Set GPS Baud Rate to 115200 */
#define PMTK_SET_GPS_BAUDRATE_115200 "$PMTK251,115200*1F\r\n"

/** @brief Output RMC & GGA sentences only. */
#define PMTK_SET_NMEA_OUTPUT_RMC_GGA "$PMTK314,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0*28\r\n"

/** @brief 10 Hz Update Rate (Ten times per second) - Requires >= 115200 baud */
#define PMTK_SET_NMEA_UPDATERATE_10HZ "$PMTK220,100*2F\r\n"

/** @brief Enables Ephemeris. */
#define PMTK_CMD_EASY_ENABLE "$PMTK869,1,1*35\r\n"

/** @brief Enables AIC for noise suppression. */
#define PTMK_CMD_AIC_MODE_ON "$PMTK286,1*23\r\n"

/** @brief Enable SBAS search*/
#define PMTK_API_SET_SBAS_ENABLE "$PMTK313,1*2E\r\n"

/** @brief Set SBAS to Integrity Mode */
#define PMTK_API_SET_SBAS_MODE "$PMTK319,1*24\r\n" 

/** @brief Enable WAAS */
#define PMTK_API_SET_DGPS_MODE "$PMTK301,2*2E\r\n"

/** @brief Disable: Nav Speed threshold is set to 0 m/sec  */
#define PMTK_SET_NAV_SPEED_THD_DISABLE "$PMTK386,0*23\r\n"

void setup() {
  Serial.begin(115200);
  while (!Serial);  // Wait for serial terminal to open

  Serial.println(F("Starting GPS Configuration Commands..."));
  Serial.println(F("Transmitting Configuration Commands..."));

  // Starts the Hardware Serial connection to the GPS at the factory default baud rate
  GPS_PORT.begin(DEFAULT_GPS_BAUDRATE);

  // Change GPS Baud Rate to 115200 
  GPS_PORT.print(PMTK_SET_GPS_BAUDRATE_115200);  delay(100);
  GPS_PORT.flush(); // Wait for command to fully transmit
  GPS_PORT.end();
  GPS_PORT.begin(115200); // Switch to a faster baud rate

  // Configure Output Sentences
  Serial.println(F("Configuring NMEA Output..."));
  GPS_PORT.print(PMTK_SET_NMEA_OUTPUT_RMC_GGA);  delay(100);

  // Change Update Rate to 10 Hz (Requires the 115200 baud we set above)
  GPS_PORT.print(PMTK_SET_NMEA_UPDATERATE_10HZ); delay(100);

  // Advanced Configuration (SBAS/WAAS)
  Serial.println(F("Enabling Advanced Features..."));
  GPS_PORT.print(F(PMTK_CMD_EASY_ENABLE));            delay(100);
  GPS_PORT.print(F(PTMK_CMD_AIC_MODE_ON));            delay(100);
  GPS_PORT.print(F(PMTK_API_SET_SBAS_ENABLE));        delay(100);
  GPS_PORT.print(F(PMTK_API_SET_SBAS_MODE));          delay(100);
  GPS_PORT.print(F(PMTK_API_SET_DGPS_MODE));          delay(100);
  GPS_PORT.print(F(PMTK_SET_NAV_SPEED_THD_DISABLE));  delay(100);

  // GPS_PORT.begin(115200);

  Serial.println(F("GPS configuration complete."));
  Serial.println(F("==========================="));
}

void loop() {
  static uint32_t last_print_time = 0;
  uint32_t current_millis = millis();

  // Process incoming NMEA sentences from the Adafruit Ultimate GPS
  while (gps.available(GPS_PORT)) {
    gpsFix = gps.read();
    
    // Note: If you configure NMEA to output *only* RMC, gpsFix.satellites will no longer
    // provide the number of visable satellites the GPS is locked on to, as that data 
    // comes from GGA/GSV. The code below remains safe, but will always evaluate to false 
    // if GGA is off.
    if (current_millis - last_print_time >= 1000) {
      last_print_time = current_millis;

      // Check if the parsing engine has a valid satellite count structural lock
      if (gpsFix.valid.satellites) {
        const uint8_t satCount = gpsFix.satellites;
        
        Serial.print(F("[STATUS] Satellites Tracked: "));
        Serial.print(satCount);

        // Evaluate 2D/3D fix threshold markers
        if (gpsFix.valid.location) {
          if (satCount >= 4 && gpsFix.valid.altitude) {
            Serial.println(F(" -> 3D Fix Locked (Accurate Position + Altitude)"));
            Serial.print(F("Altitude: "));
            Serial.print(gpsFix.altitude_cm() / 100);
            Serial.println(F("m"));

            latLonFix();
          } 
          else if (satCount >= 3) {
            Serial.println(F(" -> 2D Fix Locked (Position Only)"));
            latLonFix();
          }
        } 
        else {
          Serial.println(F(" -> No Lock (Acquiring Satellites...)"));
        }
      } 
      else {
        Serial.println(F("[WARN] Data received, but satellite metrics are not yet valid."));
      }
      
      Serial.println(F("------------------------------------------------------------------------------"));
    }
  }  
}

void latLonFix() {
  Serial.print(F("Location: "));
  Serial.print(gpsFix.latitude(), 6);
  Serial.print(F(", "));
  Serial.println(gpsFix.longitude(), 6);
}
