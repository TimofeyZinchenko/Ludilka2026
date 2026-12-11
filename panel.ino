#include <MD_MAX72xx.h>
#include <SPI.h>

// --- CONFIGURATION ---
// HARDWARE_TYPE: FC16_HW is the most common for generic blue/red modules. 
// If your display is rotated or mirrored, change this to PAROLA_HW or GENERIC_HW.
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW

#define MAX_DEVICES 10  // You have 10 matrices in series
#define CS_PIN    5     // GPIO 5 for Chip Select / LOAD

// Create an instance of the library
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

void setup() {
  // Initialize the library
  mx.begin();
  
  // Set brightness (0 to 15). Kept low at 2 to prevent power supply issues.
  mx.control(MD_MAX72XX::INTENSITY, 2); 
  
  // Turn on the display update
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  
  // Clear all matrices at startup
  mx.clear();
}

void loop() {
  // Loop through each of the 10 matrices one by one
  for (int i = 0; i < MAX_DEVICES; i++) {
    
    // 1. Turn off ALL matrices first
    mx.clear(); 
    
    // 2. Turn on all LEDs for the current matrix 'i'
    for (int row = 0; row < 8; row++) {
      // 0xFF means all 8 columns in this row are turned ON
      mx.setRow(i, row, 0xFF); 
    }
    
    // 3. Wait for half a second so you can see it
    delay(500); 
  }
}