#include "objeto.hpp"
#include <fstream>

// Primer renglon del archivo: sirve para reconocer que si es un objeto
static const char* ENCABEZADO = "BabyDuck objeto";

// En el archivo, una parte vacia del cuadruplo se escribe como "_"
// (igual que en la salida de --cuadruplos, ver cuadruplos.cpp: imprimir)
static const char* VACIO = "_";

// Busqueda sencilla, una por una. Un programa tiene pocas funciones.
// La usa la maquina virtual en el cuadruplo "era" (maquina_virtual.cpp).
const FuncionObjeto* ProgramaObjeto::buscarFuncion(const std::string& nombre) const {
    for (const FuncionObjeto& funcion : funciones) {
        // "&funcion" = la direccion de esa funcion dentro del vector
        if (funcion.nombre == nombre) return &funcion;
    }
    return nullptr;
}

// ---------- Del compilador al objeto ----------

ProgramaObjeto crearObjeto(const Semantica& semantica, const GeneradorCuadruplos& cuadruplos,
                           const Memoria& memoria) {
    ProgramaObjeto objeto;

    // 1. Funciones: se copia lo necesario de cada FuncInfo del directorio.
    //    lista() las da en orden de declaracion, y el programa siempre es
    //    la primera porque se registra en el PN1 (semantica.cpp: iniciarPrograma).
    for (const FuncInfo& funcion : semantica.directorio().lista()) {
        FuncionObjeto resumen;
        resumen.nombre          = funcion.nombre;
        resumen.inicio          = funcion.inicio;            // lo fijo el PN31 (o el PN24 en main)
        resumen.variablesInt    = funcion.variablesInt;      // lo conto semantica.cpp: guardarMemoria
        resumen.variablesFloat  = funcion.variablesFloat;
        resumen.temporalesInt   = funcion.temporalesInt;
        resumen.temporalesFloat = funcion.temporalesFloat;
        objeto.funciones.push_back(resumen);
    }

    // 2. Constantes: la tabla que lleno memoria.cpp (direccionConstante y direccionLetrero)
    objeto.constantes = memoria.listaConstantes();

    // 3. Cuadruplos: la fila completa que genero cuadruplos.cpp
    objeto.cuadruplos = cuadruplos.lista();

    return objeto;
}

// ---------- Del objeto al archivo ----------

// Para escribir un cuadruplo: la parte vacia "" se cambia por "_"
static std::string parteParaArchivo(const std::string& texto) {
    return texto.empty() ? VACIO : texto;
}

bool guardarObjeto(const ProgramaObjeto& objeto, const std::string& ruta) {
    std::ofstream archivo(ruta);          // abre (o crea) el archivo para escribir
    if (!archivo) return false;           // no se pudo crear (carpeta sin permiso, etc.)

    archivo << ENCABEZADO << "\n";

    // Seccion 1: cuantas funciones hay y un renglon por cada una
    archivo << "funciones " << objeto.funciones.size() << "\n";
    for (const FuncionObjeto& f : objeto.funciones) {
        archivo << f.nombre << " " << f.inicio << " "
                << f.variablesInt << " " << f.variablesFloat << " "
                << f.temporalesInt << " " << f.temporalesFloat << "\n";
    }

    // Seccion 2: cuantas constantes hay y un renglon por cada una.
    // El valor va al final porque un letrero puede tener espacios.
    archivo << "constantes " << objeto.constantes.size() << "\n";
    for (const Memoria::Constante& c : objeto.constantes) {
        archivo << c.direccion << " " << c.tipo << " " << c.texto << "\n";
    }

    // Seccion 3: cuantos cuadruplos hay y un renglon por cada uno
    archivo << "cuadruplos " << objeto.cuadruplos.size() << "\n";
    for (const Cuadruplo& c : objeto.cuadruplos) {
        archivo << c.operador << " " << parteParaArchivo(c.izquierdo) << " "
                << parteParaArchivo(c.derecho) << " " << parteParaArchivo(c.resultado) << "\n";
    }

    return static_cast<bool>(archivo);    // false si fallo alguna escritura
}

// ---------- Del archivo al objeto ----------

// Lee el titulo de una seccion ("funciones 2") y regresa la cantidad.
// Regresa -1 si el titulo no es el esperado.
static int leerTitulo(std::ifstream& archivo, const std::string& esperado) {
    std::string titulo;
    int cantidad = -1;
    archivo >> titulo >> cantidad;
    return (archivo && titulo == esperado) ? cantidad : -1;
}

// Al leer un cuadruplo: "_" vuelve a ser la parte vacia ""
static std::string parteDesdeArchivo(const std::string& texto) {
    return texto == VACIO ? "" : texto;
}

// "ProgramaObjeto& objeto" sin const: es un parametro de SALIDA. La funcion
// llena el objeto que le paso quien la llamo (main.cpp).
bool cargarObjeto(const std::string& ruta, ProgramaObjeto& objeto) {
    std::ifstream archivo(ruta);          // abre el archivo para leer
    if (!archivo) return false;           // el archivo no existe

    // El primer renglon debe ser el encabezado
    std::string renglon;
    std::getline(archivo, renglon);
    if (renglon != ENCABEZADO) return false;

    // Seccion 1: funciones (6 datos por renglon, separados por espacios)
    int cantidad = leerTitulo(archivo, "funciones");
    if (cantidad < 1) return false;       // al menos debe estar el programa
    for (int i = 0; i < cantidad; i++) {
        FuncionObjeto f;
        archivo >> f.nombre >> f.inicio >> f.variablesInt >> f.variablesFloat
                >> f.temporalesInt >> f.temporalesFloat;
        objeto.funciones.push_back(f);
    }

    // Seccion 2: constantes. Primero la direccion y el tipo; el valor es
    // el resto del renglon (asi un letrero conserva sus espacios).
    cantidad = leerTitulo(archivo, "constantes");
    if (cantidad < 0) return false;
    for (int i = 0; i < cantidad; i++) {
        Memoria::Constante c;
        archivo >> c.direccion >> c.tipo;
        archivo.get();                    // salta el espacio que separa el tipo del valor
        std::getline(archivo, c.texto);
        objeto.constantes.push_back(c);
    }

    // Seccion 3: cuadruplos (4 partes por renglon)
    cantidad = leerTitulo(archivo, "cuadruplos");
    if (cantidad < 1) return false;       // al menos debe estar el "end"
    for (int i = 0; i < cantidad; i++) {
        Cuadruplo c;
        archivo >> c.operador >> c.izquierdo >> c.derecho >> c.resultado;
        c.izquierdo = parteDesdeArchivo(c.izquierdo);
        c.derecho   = parteDesdeArchivo(c.derecho);
        c.resultado = parteDesdeArchivo(c.resultado);
        objeto.cuadruplos.push_back(c);
    }

    // Si falto algun dato, el archivo quedo marcado con error
    return static_cast<bool>(archivo);
}
