// ============================================================
// BabyDuck - Maquina virtual (Etapa 5)
//
// Ejecuta la fila de cuadruplos que genero el compilador. Todo lo que
// necesita viene en un ProgramaObjeto (objeto.hpp): los cuadruplos,
// las funciones con sus recursos y la tabla de constantes.
//
// Funciona como un ciclo:
//     1. toma el cuadruplo numero "actual"
//     2. hace lo que dice su operador (su codigo de operacion)
//     3. pasa al siguiente, o salta a otro si fue un goto, gosub, etc.
// y termina cuando llega al cuadruplo "end".
//
// Que hace cada codigo de operacion (los genera cuadruplos.cpp):
//     + - * /      resultado = izquierdo (operacion) derecho
//     > < != == <= >=   resultado = 1 si se cumple, 0 si no
//     =            resultado = izquierdo
//     print        escribe el valor (o el letrero) y un salto de linea
//     read         lee un numero del teclado y lo guarda
//     goto         salta al cuadruplo "resultado"
//     gotof        salta si el izquierdo vale 0 (falso)
//     era          crea el marco (la memoria) de la funcion
//     param        copia el argumento al parametro del marco nuevo
//     gosub        activa el marco nuevo y salta al inicio de la funcion
//     return       guarda el valor en la direccion de la funcion y regresa
//     endfunc      quita el marco y regresa a donde se llamo
//     end          termina el programa
// ============================================================
#ifndef MAQUINA_VIRTUAL_HPP
#define MAQUINA_VIRTUAL_HPP

#include "memoria_ejecucion.hpp"   // donde se guardan los valores
#include "objeto.hpp"              // el programa compilado

class MaquinaVirtual {
public:
    // Recibe el programa compilado y prepara la memoria.
    // El objeto debe seguir existiendo mientras la maquina se usa.
    explicit MaquinaVirtual(const ProgramaObjeto& programa);

    // Ejecuta el programa completo (la llama main.cpp)
    void ejecutar();

private:
    // Referencia: la maquina no copia el programa, usa el mismo objeto que
    // le pasaron. Por eso ese objeto debe seguir existiendo mientras corre.
    const ProgramaObjeto& programa;   // cuadruplos, funciones y constantes
    MemoriaEjecucion memoria;         // los valores de cada direccion
    int actual = 1;                   // numero del cuadruplo que se esta ejecutando

    // Cada una ejecuta una clase de cuadruplo
    void operar(const Cuadruplo& c);     // + - * / > < != == <= >=
    void imprimir(const Cuadruplo& c);   // print
    void leer(const Cuadruplo& c);       // read
    void llamar(const Cuadruplo& c);     // era
    void regresar();                     // return y endfunc
};

#endif
