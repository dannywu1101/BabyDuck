// ============================================================
// BabyDuck - Analizador semantico (Etapas 2 y 4)
//
// Archivos relacionados:
//   - parser.y: llama a estos metodos desde las reglas de la gramatica
//   - directorio_funciones.hpp y tabla_variables.hpp: las estructuras
//     que esta clase llena y consulta
//   - memoria.hpp: reparte la direccion virtual de cada variable
//   - cuadruplos.cpp: recibe lo que estos metodos regresan (la variable
//     o la funcion encontrada) para generar los cuadruplos
//
// El parser solo revisa que el programa este bien escrito. Esta
// clase revisa que tenga sentido: que no se declare un nombre dos
// veces, que no se use una variable que no existe, etc.
//
// Las acciones del parser (parser.y) llaman a estos metodos en los
// puntos neuralgicos PN1 a PN10. Con ellos se crea y se llena el
// Directorio de Funciones y las Tablas de Variables.
//
// Etapa 4: al declarar una variable se le da su direccion virtual, y
// de cada funcion se guarda donde empieza y cuanta memoria ocupa.
// ============================================================
#ifndef SEMANTICA_HPP
#define SEMANTICA_HPP

#include <string>
#include "Queue.h"                  // fila de la actividad previa (include/Queue.h)
#include "directorio_funciones.hpp" // DirectorioFunciones, FuncInfo y VarInfo
#include "memoria.hpp"              // Memoria y enum Segmento

class Semantica {
public:
    // ----- Declaraciones (crean y llenan las tablas) -----
    // PN1  program id ;      -> crea la entrada del programa (ambito global)
    void iniciarPrograma(const std::string& nombre, int linea);
    // PN2  cada id de "var a, b : tipo;" espera su tipo en una fila
    void agregarIdPendiente(const std::string& nombre, int linea);
    // PN3  ... : tipo ;      -> declara todos los ids pendientes con ese tipo
    void declararVariables(Tipo tipo);
    // PN4  tipo id (         -> registra la funcion y abre su ambito local
    void iniciarFuncion(Tipo tipoRetorno, const std::string& nombre, int linea);
    // PN5  id : tipo         -> agrega un parametro a la tabla y a la firma
    void agregarParametro(const std::string& nombre, Tipo tipo, int linea);
    // PN6  ] ;               -> cierra la funcion y regresa al ambito global
    void terminarFuncion();

    // ----- Etapa 4: datos de cada funcion para poder llamarla -----
    // PN31 antes del cuerpo de una funcion: guarda en que cuadruplo empieza
    void fijarInicioFuncion(int cuadruplo);
    // PN24 al leer "main": guarda donde empieza main y reinicia los temporales
    void iniciarMain(int cuadruplo);
    // PN25 al leer "end": guarda cuanta memoria ocupa el programa
    void terminarPrograma();

    // ----- Usos (validan contra las tablas) -----
    // Los cuatro regresan un PUNTERO a la tabla, o nullptr si hubo error.
    // Se usa puntero (y no referencia) justo porque puede no haber nada que
    // regresar. Quien lo recibe (cuadruplos.cpp) siempre revisa primero si
    // es nullptr. (Guia de punteros y referencias en tipos.hpp)
    // El puntero solo se usa en ese momento (no se guarda para despues),
    // porque apunta a un elemento de un vector y el vector puede moverlo
    // de lugar cuando crece.
    // PN7  id en una asignacion, read o expresion: debe ser una variable visible.
    //      Regresa la variable (con su tipo y su direccion).
    const VarInfo* usarVariable(const std::string& nombre, int linea);
    // PN8  id ( args )       -> debe ser una funcion declarada. Regresa la funcion.
    const FuncInfo* llamarFuncion(const std::string& nombre, int linea);
    // PN9  llamada dentro de una expresion: la funcion no puede ser void.
    //      Regresa la funcion.
    const FuncInfo* usarLlamadaComoValor(const std::string& nombre, int linea);
    // PN10 return            -> solo en funciones que regresan int o float.
    //      Regresa la funcion en la que estamos.
    const FuncInfo* validarReturn(int linea);

    // Imprime "Error semantico (linea N): mensaje" y lo cuenta.
    // Tambien lo usa el generador de cuadruplos (errores de tipos).
    void error(int linea, const std::string& mensaje);

    // Cuantos errores semanticos se han reportado
    int errores() const { return numErrores; }

    // Acceso de solo lectura al directorio (para imprimirlo con --tablas).
    // Regresa una referencia const: se ve el directorio real, sin copiarlo
    // y sin poder modificarlo.
    const DirectorioFunciones& directorio() const { return directorio_; }

private:
    // Un id de "var a, b : int;" que todavia no sabe su tipo
    struct IdPendiente {
        std::string nombre;
        int linea;
    };

    DirectorioFunciones directorio_;   // todas las funciones y sus tablas de variables
    Queue<IdPendiente> pendientes;     // ids que esperan su tipo (PN2 -> PN3)
    std::string nombrePrograma;        // nombre del programa: su tabla guarda las globales
    std::string nombreAmbito;          // donde estamos: el programa (global/main) o una funcion
    // Una funcion doblemente declarada no entra al directorio, pero su
    // cuerpo se sigue revisando en este ambito aparte.
    FuncInfo descartada;
    bool enDescartada = false;
    int numErrores = 0;

    // Ayudas internas (explicadas en semantica.cpp).
    // global() y ambitoActual() regresan una referencia SIN const: se usan
    // para modificar la funcion que esta guardada en el directorio.
    FuncInfo& global();
    FuncInfo& ambitoActual();
    bool enFuncion() const;
    bool declarar(const VarInfo& variable);
    void guardarMemoria(FuncInfo& funcion, Segmento variables);
    bool yaExisteEnGlobal(const std::string& nombre, int linea);
    void reportarDuplicado(const std::string& nombre, int linea,
                           const char* comoQue, int lineaPrevia);
};

// Instancia unica que usan el parser y main (definida en parser.y)
extern Semantica semantica;

#endif
