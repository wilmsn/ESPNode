#ifndef _SENSOR_DUMMY_H_
#define _SENSOR_DUMMY_H_
/***************************************************************************************
 ***************************************************************************************/
#include "base_generic.h"

/**
 * Die folgende Zeile sorgt dafür das der Eingang A0 nicht genutzt wird um die interne Spannung zu messen!
 */

/**
 * @brief Ein abgeleitetes Objekt um einen Dummy Messwert darzustellen.
 * Keine Gerätetreiber benötigt.
 */
class Sensor_Dummy : public Base_Generic {

public:
    /**
     * @brief Die normale Initialisierung aus Sensor_Generic erweitert um eine Messung des LDR damit dieser sofort nach dem Start verfügbar ist.
     * @param _keyword Das Schlüsselwort auf das dieser Sensor reagiert
     * @param _label Der Bezeichner des Messwertes
     * @param _value Der Wert des Messwertes
     * @param _unit Der Wert des Messwertes
     */
    void begin(const char* _keyword, const char* _html_label, int _value, const char* _unit);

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

    /**
     * @brief Der numerische Messwert
     */
    int            value;

    char  unit[10];
    
    /**
     * @brief Die Startzeit in Unix Sekunden - Initialwert 0 sorgt für sofortige Messung beim Start
     */
    time_t         measure_starttime = 0;

};

#endif