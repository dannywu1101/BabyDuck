// ============================================================
// BabyDuck - Tipos de dato
//
// Este archivo lo incluyen casi todos los demas: define como se
// representa un tipo (int, float, void) dentro del compilador.
//   - tabla_variables.hpp: el tipo de cada variable
//   - directorio_funciones.hpp: el tipo que regresa cada funcion
//   - cubo_semantico.hpp: el tipo que resulta de una operacion
//   - cuadruplos.hpp: la pila de tipos
//   - parser.y: las reglas "type" y "func_type" regresan un Tipo
// ============================================================
#ifndef TIPOS_HPP      // estas 2 lineas y el #endif del final evitan que el
#define TIPOS_HPP      // archivo se incluya dos veces en la misma compilacion

// Nombres en espanol porque Bison ya define INT, FLOAT y VOID como tokens.
// int y float se pueden declarar en variables y parametros.
// void solo aplica al tipo de regreso de una funcion.
// ERROR es el resultado del cubo semantico cuando una operacion no es valida.
enum class Tipo { ENTERO, FLOTANTE, VACIO, ERROR };

// Texto de cada tipo, para imprimir las tablas y los mensajes de error.
// "inline" permite definir la funcion aqui, en el header, aunque varios
// archivos .cpp lo incluyan.
inline const char* nombreTipo(Tipo tipo) {
    switch (tipo) {
        case Tipo::ENTERO:   return "int";
        case Tipo::FLOTANTE: return "float";
        case Tipo::VACIO:    return "void";
        default:             return "error";
    }
}

#endif
