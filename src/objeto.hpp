// ============================================================
// BabyDuck - Archivo objeto (.obj)
//
// El archivo objeto es lo que el COMPILADOR le entrega a la MAQUINA
// VIRTUAL. Es un archivo de texto con las 3 cosas que la maquina
// virtual necesita para ejecutar un programa:
//
//   1. Las funciones: nombre, cuadruplo donde empiezan y recursos
//      (cuantas variables y temporales int y float usan).
//   2. La tabla de constantes: direccion, tipo y valor.
//   3. La fila de cuadruplos.
//
// Ejemplo de un archivo .obj:
//
//     BabyDuck objeto
//     funciones 2
//     ejemplo 5 2 0 1 0          <- nombre inicio varInt varFloat tempInt tempFloat
//     doble 2 1 0 1 0
//     constantes 2
//     7000 int 2                 <- direccion tipo valor
//     9000 letrero "hola"
//     cuadruplos 3
//     goto _ _ 5                 <- operador izquierdo derecho resultado
//     ...
//
// Quien usa este archivo:
//   - main.cpp           crea el objeto al compilar y lo guarda o lo carga
//   - maquina_virtual.*  ejecuta los cuadruplos del objeto
//   - memoria_ejecucion.* usa las funciones y las constantes del objeto
// ============================================================
#ifndef OBJETO_HPP
#define OBJETO_HPP

#include <string>
#include <vector>
#include "cuadruplos.hpp"   // struct Cuadruplo y la clase GeneradorCuadruplos
#include "memoria.hpp"      // Memoria::Constante (direccion, tipo y texto)
#include "semantica.hpp"    // Semantica: de ahi sale el Directorio de Funciones

// Lo que la maquina virtual necesita saber de una funcion.
// Es un resumen de FuncInfo (directorio_funciones.hpp): no lleva la
// tabla de variables porque al ejecutar ya no se usan los nombres.
struct FuncionObjeto {
    std::string nombre;        // nombre de la funcion (lo usan era y gosub)
    int inicio = 0;            // numero del cuadruplo donde empieza su codigo
    int variablesInt = 0;      // recursos: cuantas variables int usa
    int variablesFloat = 0;    //           cuantas variables float usa
    int temporalesInt = 0;     //           cuantos temporales int usa
    int temporalesFloat = 0;   //           cuantos temporales float usa
};

// Todo el programa ya compilado
struct ProgramaObjeto {
    // La PRIMERA funcion es el programa: sus "variables" son las globales
    // y sus temporales son los de main. Despues van las funciones declaradas.
    std::vector<FuncionObjeto> funciones;
    // Las constantes y los letreros (struct Constante de memoria.hpp)
    std::vector<Memoria::Constante> constantes;
    // Los cuadruplos, en orden (struct Cuadruplo de cuadruplos.hpp)
    std::vector<Cuadruplo> cuadruplos;

    // Busca una funcion por su nombre. Regresa nullptr si no existe.
    const FuncionObjeto* buscarFuncion(const std::string& nombre) const;
};

// Arma el objeto con lo que dejo el compilador en sus 3 estructuras:
// el directorio (semantica), la fila (cuadruplos) y las constantes (memoria)
ProgramaObjeto crearObjeto(const Semantica& semantica, const GeneradorCuadruplos& cuadruplos,
                           const Memoria& memoria);

// Escribe el objeto en un archivo de texto. Regresa false si no se pudo.
bool guardarObjeto(const ProgramaObjeto& objeto, const std::string& ruta);

// Lee un archivo objeto. Regresa false si no existe o no tiene el formato.
bool cargarObjeto(const std::string& ruta, ProgramaObjeto& objeto);

#endif
