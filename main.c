/**
* @Project:        Procesory DSP - DSK6713-AudioEffects
* @Description:    Plik główny projektu
* @File:           main.c
*
* @Author:         Paweł Dąbal (pawel.dabal@wat.edu.pl)
* @Date:           2025.03.07
*/
 
#include "pdsp.h"
#include "generator.h"
#include "filter_fir.h"
#include "filter_iir.h"
 
#include "modulation.h"
 
#define PROJECT_TEST 6
 
// Przykładowa konfiguracja do umieszczenia zmiennej w pamięci zewnętrznej SDRAM
#pragma DATA_SECTION (delayBuffer, ".EXT_RAM");
float delayBuffer[1024];
 
int main(void) {
  float sampleInFloat[2] = {0.0f};
  float sampleOutFloat[2] = {0.0f};
 
  PDSP_Init();
  /* ------------------------------------------------------------------------------------------- */
  /* Sekcja SETUP: BEGIN ----------------------------------------------------------------------- */
  const char* textToSend = "Znaki";
  const uint8_t bitCount = strlen(textToSend) * 8;
 
  uint8_t* bitsToSend = (uint8_t*)malloc(bitCount);
  uint8_t i;
  for(i = 0; i < bitCount; ++i)
      bitsToSend[i] = (textToSend[i / 8] >> (i % 8)) & 1; //LSBFIRST
#if (PROJECT_TEST == 0)
  MOD_AM_TX_Handle_t handle;
  MOD_AM_TX_Init(&handle, 1000, 1, 1);
#elif (PROJECT_TEST == 1)
  MOD_PM_TX_Handle_t handle;
  MOD_PM_TX_Init(&handle, 1000, 1, 3);
#elif (PROJECT_TEST == 2)
  MOD_FM_TX_Handle_t handle;
  MOD_FM_TX_Init(&handle, 4000, 1, 500);
#elif (PROJECT_TEST == 3)
  MOD_ASK_TX_Handle_t handle;
  MOD_ASK_TX_Init(&handle, 1000, 1, 0, 1, bitsToSend, bitCount, 10);
#elif (PROJECT_TEST == 4)
  MOD_PSK_TX_Handle_t handle;
  MOD_PSK_TX_Init(&handle, 1000, 1, bitsToSend, bitCount, 10);
#elif (PROJECT_TEST == 5)
  MOD_FSK_TX_Handle_t handle;
  MOD_FSK_TX_Init(&handle, 1, 800, 1200, bitsToSend, bitCount, 0.01f);
#elif (PROJECT_TEST == 6)
  MOD_AM_TX_Handle_t handleTX;
  MOD_AM_TX_Init(&handleTX, 1000, 0.5, 1);
  MOD_AM_RX_Handle_t handle;
  MOD_AM_RX_Init(&handle, 200);
#endif
  /* ------------------------------------------------------------------------------------------- */
  /* Sekcja SETUP: END ------------------------------------------------------------------------- */
  /* ------------------------------------------------------------------------------------------- */
  while (1) {
    PDSP_SampleUpdate();
    // Uruchomienie procesu przetwarzania sygnału jeżeli dostępne są nowe dane
    if (pdspHandle.SampleNew == true) {
      // Odczyt znacznika czasu rozpoczęcia przetwarzania
      PDSP_TIM_GetCounter(PDSP_TIM_Id_0, &pdspHandle.Processing.Stamp.Start);
      // Odczyt próbek z wejścia
      PDSP_CODEC_GetSampleStereoFloat(&sampleInFloat[0], &sampleInFloat[1]);
      /* --------------------------------------------------------------------------------------- */
      /* Sekcja LOOP: BEGIN -------------------------------------------------------------------- */
      /* --------------------------------------------------------------------------------------- */
#if (PROJECT_TEST == 0)      
      // 0. Test setup ------------------------------------------------------------------------- */
//      sampleOutFloat[LEFT] = sampleInFloat[LEFT];
      sampleOutFloat[LEFT] = sampleInFloat[LEFT];
      sampleOutFloat[RIGHT] = MOD_AM_TX_Calc(&handle, sampleInFloat[LEFT]);
      // 
#elif (PROJECT_TEST == 1)      
      // 1. Testowanie układów podstawowych
      sampleOutFloat[LEFT] = sampleInFloat[LEFT];
      sampleOutFloat[RIGHT] = MOD_PM_TX_Calc(&handle, sampleInFloat[LEFT]);
      // ...
#elif (PROJECT_TEST == 2)      
      sampleOutFloat[LEFT] = sampleInFloat[LEFT];
      sampleOutFloat[RIGHT] = MOD_FM_TX_Calc(&handle, sampleInFloat[LEFT]);
 
#elif (PROJECT_TEST == 3)
      sampleOutFloat[RIGHT] = MOD_ASK_TX_Calc(&handle);
#elif (PROJECT_TEST == 4)
      sampleOutFloat[RIGHT] = MOD_PSK_TX_Calc(&handle);
#elif (PROJECT_TEST == 5)
      sampleOutFloat[RIGHT] = MOD_FSK_TX_Calc(&handle);
#elif (PROJECT_TEST == 6)
      sampleOutFloat[RIGHT] = MOD_AM_TX_Calc(&handleTX, sampleInFloat[LEFT]);
      sampleOutFloat[LEFT] = MOD_AM_RX_Calc(&handle, sampleOutFloat[RIGHT]);
#endif
      /* --------------------------------------------------------------------------------------- */
      /* Sekcja LOOP: END ---------------------------------------------------------------------- */
      /* --------------------------------------------------------------------------------------- */
      // Zapis przetworzonych próbek do wyjścia
      PDSP_CODEC_SetSampleStereoFloat(sampleOutFloat[LEFT], sampleOutFloat[RIGHT]);
      // Zerowanie flagi obecności nowych danych
      pdspHandle.SampleNew = false;
      // Odczyt znacznika czasu zakończenia przetwarzania
      PDSP_TIM_GetCounter(PDSP_TIM_Id_0, &pdspHandle.Processing.Stamp.Stop);
      // Obliczenie czasu przetwarzania
      PDSP_CalculateProcessingTimeNs();
    }
  }
}