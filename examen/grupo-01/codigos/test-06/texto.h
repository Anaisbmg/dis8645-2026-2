// =============================================================
//  texto.h  -  escribir numeros como texto
// =============================================================
//  reemplaza a snprintf, que ocupa varios kb y no cabia en la memoria
//  flash del daisy (128 kb)
// =============================================================
#pragma once

// escribe "numero" (0 o positivo) en "destino" y devuelve cuantas letras
// escribio. "cifras" rellena con ceros a la izquierda (cifras = 2 -> "06")
inline int EscribirNumero(char* destino, unsigned long numero, int cifras = 1)
{
    // se arman las cifras al reves (de la ultima a la primera) y despues
    // se dan vuelta
    char reves[12];
    int  cantidad = 0;
    do
    {
        reves[cantidad++] = (char)('0' + numero % 10);
        numero /= 10;
    } while(numero > 0 || cantidad < cifras);

    for(int i = 0; i < cantidad; i++)
        destino[i] = reves[cantidad - 1 - i];
    destino[cantidad] = 0; // fin del texto
    return cantidad;
}
