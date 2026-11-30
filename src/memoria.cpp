#include "memoria.hpp"
#include <cstdio>
#include <cstdlib>   // exit

// Bloque de los letreros: es el ultimo (9000 - 9999)
static const int BLOQUE_LETREROS = NUM_BLOQUES - 1;

// Numero de bloque de un segmento y tipo. Los bloques van en este orden:
//   0 global int    1 global float    2 local int      3 local float
//   4 temporal int  5 temporal float  6 constante int  7 constante float
// El segmento vale 0, 1, 2 o 3 (enum Segmento de memoria.hpp). Cada uno
// ocupa 2 bloques: primero el int y luego el float.
// Ejemplo: LOCAL (1) y float -> 1 * 2 + 1 = bloque 3.
static int bloqueDe(Segmento segmento, Tipo tipo) {
    return static_cast<int>(segmento) * 2 + (tipo == Tipo::FLOTANTE ? 1 : 0);
}

// Toma la siguiente direccion libre del bloque.
// Ejemplo: bloque 1 (global float) con 2 usadas -> 1000 + 1*1000 + 2 = 2002
int Memoria::tomar(int bloque) {
    if (usados[bloque] == TAMANO_BLOQUE) {
        // Un programa con mas de 1000 datos de la misma clase no cabe
        fprintf(stderr, "Error de memoria: se acabaron las direcciones del bloque %d - %d\n",
                DIRECCION_BASE + bloque * TAMANO_BLOQUE,
                DIRECCION_BASE + (bloque + 1) * TAMANO_BLOQUE - 1);
        exit(1);
    }
    int direccion = DIRECCION_BASE + bloque * TAMANO_BLOQUE + usados[bloque];
    usados[bloque]++;      // la siguiente vez se reparte la que sigue
    return direccion;
}

// La llaman semantica.cpp (variables, parametros y valor de regreso)
// y cuadruplos.cpp (temporales).
int Memoria::nuevaDireccion(Segmento segmento, Tipo tipo) {
    // Un tipo void o error no ocupa memoria
    if (tipo != Tipo::ENTERO && tipo != Tipo::FLOTANTE) return SIN_DIRECCION;
    return tomar(bloqueDe(segmento, tipo));
}

// Busca la constante; si es nueva le da una direccion y la guarda.
// Un int nunca se confunde con un float ni con un letrero porque su
// texto es distinto: 5, 5.0 y "5".
int Memoria::constante(const std::string& texto, int bloque, const char* tipo) {
    if (indice.contains(texto)) return indice.get(texto);   // ya tenia direccion

    int direccion = tomar(bloque);                              // es nueva: se le reparte una
    indice.put(texto, direccion);                               // para encontrarla despues
    constantes.push_back(Constante{ texto, tipo, direccion });  // para la tabla de constantes
    return direccion;
}

// PN11: la llama cuadruplos.cpp (agregarConstante) con cada 5 o 3.14.
// nombreTipo (tipos.hpp) da el texto "int" o "float".
int Memoria::direccionConstante(const std::string& texto, Tipo tipo) {
    return constante(texto, bloqueDe(Segmento::CONSTANTE, tipo), nombreTipo(tipo));
}

// PN21: la llama cuadruplos.cpp (generarPrintLetrero) con cada "hola"
int Memoria::direccionLetrero(const std::string& texto) {
    return constante(texto, BLOQUE_LETREROS, "letrero");
}

// La llama semantica.cpp al empezar cada funcion (iniciarFuncion) y al
// empezar main (iniciarMain). Las globales y las constantes no se tocan.
void Memoria::reiniciarLocales() {
    usados[bloqueDe(Segmento::LOCAL, Tipo::ENTERO)] = 0;
    usados[bloqueDe(Segmento::LOCAL, Tipo::FLOTANTE)] = 0;
    usados[bloqueDe(Segmento::TEMPORAL, Tipo::ENTERO)] = 0;
    usados[bloqueDe(Segmento::TEMPORAL, Tipo::FLOTANTE)] = 0;
}

// La usa semantica.cpp (guardarMemoria) para anotar cuanta memoria ocupa
// cada funcion
int Memoria::usadas(Segmento segmento, Tipo tipo) const {
    return usados[bloqueDe(segmento, tipo)];
}

// La llama main.cpp en el modo --cuadruplos
void Memoria::imprimirConstantes() const {
    printf("Tabla de constantes\n");
    if (constantes.empty()) {
        printf("  (sin constantes)\n");
        return;
    }
    printf("  %-10s %-8s %s\n", "direccion", "tipo", "valor");
    for (const Constante& c : constantes) {
        printf("  %-10d %-8s %s\n", c.direccion, c.tipo.c_str(), c.texto.c_str());
    }
}
