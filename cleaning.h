#pragma once
#include <Arduino.h>

// Bo phan ve sinh: 1 relay (PIN_CLEANING_RELAY) dong/cat nguon 12V cho quat hut + 2 choi quet.
// Relay tu bat theo che do dang chay: AUTO luon bat, MANUAL / DOCK tuy CLEANING_IN_MANUAL /
// CLEANING_IN_DOCK, IDLE luon tat. Nen moi lenh START / STOP / SET_MODE / RETURN_TO_DOCK
// tu app deu tu dieu khien duoc relay.

void cleaningInit();

// Goi lien tuc trong loop(), sau navUpdate()
void cleaningUpdate();
