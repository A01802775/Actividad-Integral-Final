#include <iostream>
#include <ctime>
#include <string>
#include <utility>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <fstream>
#include <sstream>

using std::cout;
using std::string;
using std::pair;
using std::vector;
using std::unordered_map;

/*
    Descripcion: Lee la bitácora ordenada por fecha y hora (equipo3_ordenado.csv, salida de la
    Actividad Integral 1) y cuenta los "accesos cercanos" de cada dominio destino usando un
    unordered_map. Un acceso cercano son dos conexiones al mismo dominio/ip destino en una
    ventana de 30 segundos (sin importar la IP de origen). Al final despliega los 10 dominios
    con más accesos cercanos.

    Este codigo estará detallladamente comentado para una mejor colaboración
    de equipo.

    Miembros Del Equipo:
    José Angel Gabriel Carrillo Gamboa A01802775
    José Maria Avilés Díaz  A01803596

    Fecha de modificacion: 03/12/2026

    Link En Línea: https://github.com/A01802775/Actividad-Integral-Final
    Link En Jdoodle: https://www.jdoodle.com/ga/kxws-6hdm-bf3b

    La logica de este código fue:
    (1) Leer Archivo -> (2) Convertir Fecha-Hora A time_t -> (3) Guardar/Actualizar En El Mapa -> (4) Top 10 Accesos Cercanos
*/

// Ventana de tiempo (en segundos) que define un "acceso cercano".
const int VENTANA_SEGUNDOS = 30;

// Cuántos dominios vamos a desplegar al final.
const int TOP_DOMINIOS = 10;

/*
    Función Modular (Pensada para reutilizarse): Convierte la fecha "dd-mm-aaaa" y la hora "hh:mm:ss"
    de la bitácora a time_t, para poder restar dos accesos con difftime.
    Usamos struct tm igual que en la Actividad Integral 1 y después mktime para pasarlo a time_t.
*/
time_t convertir_fecha_hora(const string &fecha, const string &hora) {
    int dia = 0, mes = 0, anio = 0, hh = 0, mm = 0, ss = 0;
    char sep = ' '; // 'sep' se traga los '-' y los ':'

    std::stringstream ssFecha(fecha);
    ssFecha >> dia >> sep >> mes >> sep >> anio;

    std::stringstream ssHora(hora);
    ssHora >> hh >> sep >> mm >> sep >> ss;

    std::tm ts{};
    ts.tm_mday = dia;
    ts.tm_mon = mes - 1;       // tm cuenta los meses desde 0
    ts.tm_year = anio - 1900;  // tm cuenta los años desde 1900
    ts.tm_hour = hh;
    ts.tm_min = mm;
    ts.tm_sec = ss;
    ts.tm_isdst = 0;           // Sin horario de verano, así todas las fechas se convierten igual

    return std::mktime(&ts);
}

/*
    Función Para El Ordenamiento Del Top: Compara dos pares (dominio, accesos cercanos).
    Primero gana el que tenga más accesos; si empatan, se ordenan alfabéticamente
    para que el resultado siempre salga igual.
*/
bool mayor_accesos(const pair<string, int> &a, const pair<string, int> &b) {
    if (a.second != b.second) {
        return a.second > b.second;
    }
    return a.first < b.first;
}

int main() {
    /*
        Nuestro Mapa (Lo pide la actividad):
        Llave: Dominio destino (string)
        Valor: Par con (acceso más reciente como time_t, contador de accesos cercanos)
    */
    unordered_map<string, pair<time_t, int>> mapa;

    // Paso 1: Abrir El Archivo y Manejo De Errores (Este lo obtuvimos de la Actividad Integral 1)
    std::ifstream archivo("equipo3_ordenado.csv");
    if (!archivo.is_open()) {
        cout << "Error al abrir el archivo, revisa que equipo3_ordenado.csv este en la misma carpeta.\n";
        return 1;
    }

    // Paso 1.5: Lectura Del Archivo Linea Por Linea
    string linea = "";
    int eventos = 0; // Cuántos eventos leímos
    while (getline(archivo, linea)) {
        // El archivo se generó en Windows, por eso quitamos el '\r' del final si viene
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        if (linea.empty()) continue;

        /*
            Paso 2: Separación De Columnas
            Formato: fecha, hora, ip origen, puerto origen, dominio origen, ip destino, puerto destino, dominio destino
            Nos importan la fecha, la hora, la IP destino y el dominio destino.
        */
        std::stringstream ss(linea);
        string fecha, hora, ip_o, port_o, domain_o, ip_d, port_d, domain_d;
        getline(ss, fecha, ',');
        getline(ss, hora, ',');
        getline(ss, ip_o, ',');
        getline(ss, port_o, ',');
        getline(ss, domain_o, ',');
        getline(ss, ip_d, ',');
        getline(ss, port_d, ',');
        getline(ss, domain_d, ',');

        // Paso 2.5: Identificar fecha-hora como acceso actual
        time_t accesoActual = convertir_fecha_hora(fecha, hora);

        /*
            Paso 2.8: Identificar dominio destino
            NOTA: La actividad define el acceso cercano por "dominio/ip destino". Hay conexiones sin
            dominio ('-'), como las del DNS 1.1.1.1. Si usáramos '-' como llave, todas esas IPs
            distintas se juntarían en un solo dominio falso, así que en ese caso usamos la IP destino.
        */
        string destino = domain_d;
        if (destino == "-" || destino.empty()) {
            destino = ip_d;
        }

        // Paso 3: Revisar si el dominio ya existe en el mapa (con count, como pide la actividad)
        if (mapa.count(destino) == 0) {
            // Si no existe: lo agregamos con el acceso actual y contador = 0
            mapa[destino] = {accesoActual, 0};
        } else {
            // Si ya existe: comparamos el acceso actual con el más reciente
            pair<time_t, int> &valor = mapa[destino];
            double diferencia = std::difftime(accesoActual, valor.first);

            // Si la diferencia es menor o igual a 30 segundos, es un acceso cercano
            if (diferencia <= VENTANA_SEGUNDOS) {
                valor.second++;
            }

            // Actualizamos el acceso más reciente al acceso actual
            valor.first = accesoActual;
        }
        ++eventos;
    }
    archivo.close();

    // Mensaje de exito de prueba
    cout << "Bitacora leida con exito.\n";
    cout << "Eventos leidos: " << eventos << "\n";
    cout << "Dominios/IPs destino distintos en el mapa: " << mapa.size() << "\n\n";

    /*
        Paso 4: Identificar Los 10 Dominios Con Más Accesos Cercanos
        El unordered_map no guarda orden, así que pasamos (dominio, contador) a un vector y lo ordenamos.
    */
    vector<pair<string, int>> ranking{};
    for (const auto &elemento : mapa) {
        ranking.push_back({elemento.first, elemento.second.second});
    }
    std::sort(ranking.begin(), ranking.end(), mayor_accesos);

    int n = TOP_DOMINIOS;
    if (n > (int)ranking.size()) {
        n = ranking.size();
    }

    // Salida
    cout << "Top " << n << " dominios con mas accesos cercanos (ventana de "
         << VENTANA_SEGUNDOS << " segundos):\n";
    for (int i = 0; i < n; ++i) {
        cout << i + 1 << ". " << ranking[i].first << ": " << ranking[i].second << "\n";
    }

    // NOTA: Si hay dominios empatados con el ultimo lugar del top los avisamos, para no esconderlos.
    if (n > 0) {
        int empatados = 0;
        for (int i = n; i < (int)ranking.size() && ranking[i].second == ranking[n - 1].second; ++i) {
            ++empatados;
        }
        if (empatados > 0) {
            cout << "(Hay " << empatados << " dominio(s) mas empatados con "
                 << ranking[n - 1].second << " accesos cercanos)\n";
        }
    }

    return 0;
}
