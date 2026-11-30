// ============================================================
// BabyDuck - Programa principal
//
// Aqui empieza todo: lee los argumentos, decide que hacer y llama
// a las demas partes del compilador.
//
// Uso:
//   ./babyduck archivo.bd                -> analiza lexico, sintaxis y semantica
//   ./babyduck --tokens archivo.bd       -> solo imprime los tokens
//   ./babyduck --tablas archivo.bd       -> analiza e imprime el Directorio de
//                                           Funciones y las Tablas de Variables
//   ./babyduck --cuadruplos archivo.bd   -> analiza e imprime la fila de cuadruplos
//                                           y la tabla de constantes
//   ./babyduck --compilar archivo.bd     -> analiza y genera el archivo objeto
//                                           archivo.obj (ver objeto.hpp)
//   ./babyduck --ejecutar archivo.bd     -> analiza y, si no hay errores, ejecuta
//                                           el programa en la maquina virtual
//   ./babyduck --ejecutar archivo.obj    -> ejecuta un archivo objeto ya compilado
//   ./babyduck --cubo                    -> imprime el cubo semantico
//
// Codigo de salida: 0 = programa valido, 1 = hay errores, 2 = uso incorrecto,
//                   3 = error al ejecutar (por ejemplo, division entre cero)
//
// Camino de un programa:
//   archivo.bd -> scanner (lexer.l) -> tokens -> parser (parser.y)
//              -> puntos neuralgicos (semantica.cpp y cuadruplos.cpp)
//              -> objeto (objeto.cpp) -> maquina virtual (maquina_virtual.cpp)
// ============================================================
#include <cstdio>
#include <cstring>               // strcmp: compara dos textos
#include <string>
#include "cuadruplos.hpp"        // cuadruplos: la fila que genero el parser
#include "cubo_semantico.hpp"    // cubo::imprimir
#include "maquina_virtual.hpp"   // MaquinaVirtual
#include "memoria.hpp"           // memoria: direcciones y tabla de constantes
#include "objeto.hpp"            // crearObjeto, guardarObjeto y cargarObjeto
#include "semantica.hpp"         // semantica: directorio de funciones y errores
#include "parser.tab.hpp"        // numeros de los tokens (lo genera Bison)

// Cosas que definen el scanner (Flex) y el parser (Bison)
// (FILE* es un puntero a un archivo abierto; char* es un puntero al
//  primer caracter de un texto. Guia de punteros en tipos.hpp)
extern FILE* yyin;       // archivo que lee el scanner
extern char* yytext;     // texto del token actual
extern int yylineno;     // linea actual
extern int lexErrors;    // errores lexicos encontrados (lexer.l)
int yylex();             // regresa el siguiente token (0 = fin del archivo)
int yyparse();           // analiza todo el programa (0 = sintaxis correcta)

// Lo que se le puede pedir al programa
enum class Modo { ANALIZAR, TOKENS, TABLAS, CUADRUPLOS, COMPILAR, EJECUTAR };

// Nombre de cada token para el modo --tokens.
// Los tokens son numeros (los define Bison en parser.y con %token);
// aqui se les pone su nombre.
static const char* tokenName(int tok) {
    switch (tok) {
        case PROGRAM: return "PROGRAM";     case MAIN: return "MAIN";
        case END: return "END";             case VAR: return "VAR";
        case VOID: return "VOID";           case INT: return "INT";
        case FLOAT: return "FLOAT";         case PRINT: return "PRINT";
        case READ: return "READ";           case WHILE: return "WHILE";
        case DO: return "DO";               case IF: return "IF";
        case ELSE: return "ELSE";           case RETURN: return "RETURN";
        case ASSIGN: return "ASSIGN";       case PLUS: return "PLUS";
        case MINUS: return "MINUS";         case MULT: return "MULT";
        case DIV: return "DIV";             case GT: return "GT";
        case LT: return "LT";               case NE: return "NE";
        case EQ: return "EQ";               case LE: return "LE";
        case GE: return "GE";
        case SEMICOLON: return "SEMICOLON"; case COMMA: return "COMMA";
        case COLON: return "COLON";         case LPAREN: return "LPAREN";
        case RPAREN: return "RPAREN";       case LBRACE: return "LBRACE";
        case RBRACE: return "RBRACE";       case LBRACKET: return "LBRACKET";
        case RBRACKET: return "RBRACKET";   case ID: return "ID";
        case CTE_INT: return "CTE_INT";     case CTE_FLOAT: return "CTE_FLOAT";
        case CTE_STRING: return "CTE_STRING";
        default: return "DESCONOCIDO";
    }
}

// Modo --tokens: solo corre el scanner e imprime "linea TOKEN texto".
// yylex() regresa 0 cuando se acaba el archivo.
static int dumpTokens() {
    int tok;
    while ((tok = yylex()) != 0) {
        printf("%d %s %s\n", yylineno, tokenName(tok), yytext);
    }
    return lexErrors == 0 ? 0 : 1;
}

// true si el texto termina con ese final. Ejemplo: "a.obj" termina en ".obj"
static bool terminaEn(const std::string& texto, const std::string& final) {
    return texto.size() >= final.size() &&
           texto.compare(texto.size() - final.size(), final.size(), final) == 0;
}

// Nombre del archivo objeto: programa.bd -> programa.obj
// (si el archivo no termina en .bd, solo se le agrega .obj)
static std::string rutaObjeto(const std::string& rutaFuente) {
    std::string base = rutaFuente;
    if (terminaEn(base, ".bd")) base = base.substr(0, base.size() - 3);   // quita ".bd"
    return base + ".obj";
}

// Ejecuta un programa ya compilado en la maquina virtual
static int ejecutar(const ProgramaObjeto& objeto) {
    MaquinaVirtual maquina(objeto);   // prepara la memoria (maquina_virtual.cpp)
    maquina.ejecutar();               // recorre los cuadruplos
    return 0;
}

// Analiza el programa completo. yyparse() va pidiendo tokens al scanner
// y ejecuta los puntos neuralgicos de parser.y, que llenan las tablas
// (semantica) y generan los cuadruplos (cuadruplos).
static int parseProgram(Modo modo, const std::string& ruta) {
    int result = yyparse();
    // Valido = sin errores de sintaxis, lexicos ni semanticos
    bool valido = result == 0 && lexErrors == 0 && semantica.errores() == 0;

    // Las tablas solo estan completas si la sintaxis fue correcta
    if (modo == Modo::TABLAS && result == 0) {
        semantica.directorio().imprimir();
        printf("\n");
    }
    // Los cuadruplos solo se muestran si el programa no tiene ningun error
    if (modo == Modo::CUADRUPLOS && valido) {
        cuadruplos.imprimir();
        printf("\n");
        memoria.imprimirConstantes();
        printf("\n");
    }

    // Al ejecutar solo se ve la salida del programa (si fue valido).
    // El objeto se arma en memoria con lo que dejo el compilador.
    if (modo == Modo::EJECUTAR && valido) {
        return ejecutar(crearObjeto(semantica, cuadruplos, memoria));
    }

    printf(valido ? "Programa valido\n" : "Programa invalido\n");

    // Al compilar se guarda el objeto en un archivo (si el programa fue valido)
    if (modo == Modo::COMPILAR && valido) {
        std::string destino = rutaObjeto(ruta);
        if (!guardarObjeto(crearObjeto(semantica, cuadruplos, memoria), destino)) {
            fprintf(stderr, "No se pudo escribir el archivo: %s\n", destino.c_str());
            return 2;
        }
        printf("Archivo objeto: %s\n", destino.c_str());
    }
    return valido ? 0 : 1;
}

// Convierte la opcion (--tokens, ...) al Modo. Regresa false si no existe.
// "Modo& modo" es un parametro de salida: aqui se llena la variable modo
// que declaro main.
static bool leerModo(const char* opcion, Modo& modo) {
    if (strcmp(opcion, "--tokens") == 0)          modo = Modo::TOKENS;
    else if (strcmp(opcion, "--tablas") == 0)     modo = Modo::TABLAS;
    else if (strcmp(opcion, "--cuadruplos") == 0) modo = Modo::CUADRUPLOS;
    else if (strcmp(opcion, "--compilar") == 0)   modo = Modo::COMPILAR;
    else if (strcmp(opcion, "--ejecutar") == 0)   modo = Modo::EJECUTAR;
    else return false;
    return true;
}

// argc = cuantos argumentos llegaron (el nombre del programa cuenta como 1)
// argv = los argumentos: argv[0] es "./babyduck", argv[1] el primero, etc.
//        "char* argv[]" es un arreglo de textos (cada char* es un texto).
int main(int argc, char* argv[]) {
    // --cubo es el unico modo que no lleva archivo
    if (argc == 2 && strcmp(argv[1], "--cubo") == 0) {
        cubo::imprimir();
        return 0;
    }

    // Con 2 argumentos solo llego el archivo: se analiza.
    // Con 3, el primero es la opcion y el segundo el archivo.
    Modo modo = Modo::ANALIZAR;
    bool usoCorrecto = argc == 2 || (argc == 3 && leerModo(argv[1], modo));
    if (!usoCorrecto) {
        fprintf(stderr, "Uso: %s [--tokens | --tablas | --cuadruplos | --compilar | --ejecutar] archivo.bd\n", argv[0]);
        fprintf(stderr, "     %s --ejecutar archivo.obj\n", argv[0]);
        fprintf(stderr, "     %s --cubo\n", argv[0]);
        return 2;
    }

    // El archivo siempre es el ultimo argumento
    const char* path = argv[argc - 1];

    // Un archivo .obj ya esta compilado: no pasa por el scanner ni el
    // parser, se carga y se ejecuta directo
    if (modo == Modo::EJECUTAR && terminaEn(path, ".obj")) {
        ProgramaObjeto objeto;
        if (!cargarObjeto(path, objeto)) {
            fprintf(stderr, "No se pudo leer el archivo objeto: %s\n", path);
            return 2;
        }
        return ejecutar(objeto);
    }

    // Cualquier otro caso: se abre el programa fuente para el scanner
    yyin = fopen(path, "r");
    if (yyin == nullptr) {       // fopen regresa nullptr si no pudo abrir el archivo
        fprintf(stderr, "No se pudo abrir el archivo: %s\n", path);
        return 2;
    }

    int status = modo == Modo::TOKENS ? dumpTokens() : parseProgram(modo, path);
    fclose(yyin);
    return status;
}
