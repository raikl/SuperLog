#ifndef GRASP_PP_ESTRICTO_CONFIG_HPP
#define GRASP_PP_ESTRICTO_CONFIG_HPP

#include <string>

// ============================================================================
// CONFIGURACION PRODUCTO-PRIMERO-ESTRICTA-GRASP
// ============================================================================
// Editar este archivo y recompilar. No se usa archivo .txt externo ni variables
// de ambiente, para que funcione de forma estable en Xcode e integraciones.
//
// Modo recomendado para la proxima prueba:
//     "INTERMEDIO"
//
// Modos disponibles:
//     "GREEDY"      : practicamente sin GRASP.
//     "RAPIDO"      : parecido a 05C.
//     "INTERMEDIO"  : equilibrio recomendado.
//     "INTENSIVO"   : mas cerca del GRASP pesado.
//     "PESADO"      : benchmark exploratorio, puede demorar mucho.
//     "MANUAL"      : ignora presets y usa los parametros manuales de abajo.
//
// Si USAR_PARAMETROS_MANUALES = false, basta cambiar MODO.
// Si USAR_PARAMETROS_MANUALES = true, se usan los valores manuales de abajo.
// ============================================================================

namespace GraspPPEstrictaParametros
{
    
const std::string MODO = "MANUAL";
const bool USAR_PARAMETROS_MANUALES = true;

// V5.5d2 CONSERVADOR: no perseguir cajas originales a costa de nuevas
// apariciones minusculas de producto o pallets nuevos casi vacios.
// R1 (mismo producto), D1, D2 y R0 se mantienen inalterados.
// Fracciones sobre la capacidad producto-destino (peso se valida aparte).
const bool RESCATE_CONCENTRACION_CONTROLADA = true;
const double MIN_FRACCION_CPP_NUEVA_APARICION_R3 = 0.10;
const double MIN_FRACCION_CPP_PALLET_NUEVO_R4 = 0.0; // desactivado: R4 conserva comportamiento validado

const bool USAR_GRASP = true;
const int ITER_MIN = 8;
const int ITER_MAX = 48;
const int ITER_BASE = 8;
const int GRUPOS_POR_ITER = 6;
const int RCL = 3;
const unsigned int SEED = 73129;
// FACTOR DEL GRASP EN TRABAJO: cambiar a 8 o 16 sin tocar Xcode.
// El argumento opcional de linea de comandos, si existe, tiene prioridad.
const int FACTOR_REPLICAS_GRASP = 8; // configuracion seleccionada; 4/16 disponibles
inline int& FactorReplicasExperimental() { static int factor = FACTOR_REPLICAS_GRASP; return factor; }
inline unsigned int& SemillaExperimental() { static unsigned int seed = SEED; return seed; }

const bool DEBUG_PROGRESO = false;
const bool DEBUG_ITER = false;
const int MAX_SWAPS_AJUSTE = 10000;
const bool CORTE_SI_SOBRANTE_CERO = false; // Sin corte anticipado para cualquier factor GRASP
inline bool& CorteTempranoExperimental() { static bool corte = CORTE_SI_SOBRANTE_CERO; return corte; }

}

#endif
