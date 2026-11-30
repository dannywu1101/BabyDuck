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
//
// ------------------------------------------------------------
// GUIA RAPIDA: punteros y referencias (aplica a todo el proyecto)
// ------------------------------------------------------------
// Un dato vive en algun lugar de la memoria. Hay 3 formas de pasarlo:
//
//   1. COPIA            Tipo x
//      Se hace un duplicado. Lo que se le cambie no afecta al original.
//      Se usa con datos chicos: int, bool, Tipo.
//
//   2. REFERENCIA       Tipo& x
//      Es otro nombre para el MISMO dato: no se copia nada. Siempre
//      apunta a algo que existe (no puede estar "vacia").
//        const Tipo& x  -> solo se puede leer. Es lo mas comun en los
//                          parametros: evita copiar un string o un struct.
//        Tipo& x        -> se puede leer y modificar el original.
//
//   3. PUNTERO          Tipo* x
//      Guarda la DIRECCION de memoria donde esta el dato. A diferencia
//      de la referencia, puede no apuntar a nada: entonces vale nullptr.
//      Por eso se usa cuando una busqueda puede fallar.
//        const Tipo* x  -> el dato al que apunta solo se puede leer.
//
// Simbolos que aparecen en el codigo:
//   &dato        "la direccion de dato": convierte un dato en puntero
//   *puntero     "el dato al que apunta": convierte un puntero en dato
//   p->campo     el campo del dato al que apunta p (igual que (*p).campo)
//   dato.campo   el campo de un dato o de una referencia
//   nullptr      puntero que no apunta a nada
//   if (p)       verdadero si p NO es nullptr
//
// Regla que sigue este proyecto:
//   - Buscar algo que puede no existir  -> regresa puntero (o nullptr)
//   - Pasar algo que siempre existe     -> se pasa por referencia
//
// Un texto fijo como "hola" es un const char*: un puntero a su primera
// letra. std::string es la clase de C++ que lo envuelve y lo maneja.
// ------------------------------------------------------------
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
