// Terra da Garoa

#pragma once

#include "Engine/EngineTypes.h"

/**
 * Canal do traçado que procura uma parede entre o personagem e o objeto. O nome e o que cada
 * perfil de colisão responde ficam em Config/DefaultEngine.ini.
 *
 * É separado do canal de visão para que um papel, um item ou uma gaveta aberta não escondam do
 * jogador o que está atrás deles, sem deixar de parar um tiro.
 */
inline constexpr ECollisionChannel TDGInteractionChannel = ECC_GameTraceChannel1;
