#ifndef _SENSOR_UHR_H_
#define _SENSOR_UHR_H_
/***************************************************************************************
 ***************************************************************************************/
#include "base_generic.h"

/**
 * @brief Ein abgeleitetes Objekt um einen Uhrzeit in einer Textzeile auszugebenn.
 * Keine Gerätetreiber benötigt.
 */
class Sensor_Uhr : public Base_Generic {

public:
    /**
     * @brief Die normale Initialisierung aus Sensor_Generic erweitert um eine Messung des LDR damit dieser sofort nach dem Start verfügbar ist.
     * @param _keyword Das Schlüsselwort auf das dieser Sensor reagiert
     * @param _label Der Bezeichner des Messwertes
     */
    void begin(const char* _keyword, const char* _html_label);

    /**
     * @brief Die loop Funktion wird gegelmäßig vom Hauptprogramm aufgerufen
     * @param now Die aktuelle Zeit in Unix Sekunden
     */
    void loop(time_t now);

     /**
     * @brief Initialisierung einer Webseite
     * Wenn sich ein Browser verbindet und die Webseite des Nodes aufruft, wird diese Funtion durch das 
     * Hauptprogramm aufgerufen. Die Funktion stellt ein Teil-JSON mit allen Initialisierungsdaten in "html_json" 
     * bereit. Dieses sendet das Hauptprogramm mittels Message als Websocket an den Browser.
     */
    void html_init(String& _html_init);

    /**
     * @brief Update einer Webseite
     * Wenn sich der Inhalt einer Webseite ändert wird hier der geänderte Inhalt bereitgestellt.
     */
    void html_update(String& _html_update);

private:
    int last_min = -1;
    /**
     * @brief Der numerische Messwert
     */
    char            timestr[20];

    /**
     * @brief Die Startzeit in Unix Sekunden - Initialwert 0 sorgt für sofortige Messung beim Start
     */
    time_t         measure_starttime = 0;

};

#endif