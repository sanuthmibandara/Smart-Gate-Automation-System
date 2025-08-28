#define BLYNK_TEMPLATE_ID "TMPL66TdXMxAR"  // Replace with your actual template ID
#define BLYNK_TEMPLATE_NAME "Gate automation app"  // Replace with your actual template name

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "esp_camera.h"
#include <HTTPClient.h>

// Pin Definitions
#define PIR_PIN 32       // PIR sensor pin
#define MOTOR_IN1 12     // Motor control IN1  
#define MOTOR_IN2 14     // Motor control IN2
#define MOTOR_ENA 13     // Motor enable pin A (PWM control)
#define MOTOR_ENB 15     // Motor enable pin B (PWM control)
#define LIGHT_PIN 2      // Light pin for indicator (LED)

#define CAMERA_SIOC 22    // Camera SIOC (I2C Clock)
#define CAMERA_SIOD 21    // Camera SIOD (I2C Data)
#define CAMERA_VSYNC 25   // Camera VSYNC
#define CAMERA_HREF 23    // Camera HREF
#define CAMERA_PCLK 26    // Camera PCLK
#define CAMERA_XCLK 27    // Camera XCLK
#define CAMERA_D7 19      // Camera D7
#define CAMERA_D6 18      // Camera D6
#define CAMERA_D5 5       // Camera D5
#define CAMERA_D4 4       // Camera D4
#define CAMERA_D3 16      // Camera D3
#define CAMERA_D2 17      // Camera D2
#define CAMERA_D1 33      // Camera D1 (reassigned from GPIO15)
#define CAMERA_D0 33      // Camera D0

// Blynk authentication token
const char* auth = "SAN0rbyQp7wECiBK6MvOBB_zM8Q4d3XH";  // Replace with your Blynk Auth Token

// WiFi Credentials
const char* ssid = "Damindusiriwardhana";
const char* password = "1234567899";

// Function declarations
void openGate();
void closeGate();
int calculateGateTime(bool opening);
bool isAllowed(String license_plate);
String sendImageToOcrServer(uint8_t * imageData, size_t len);

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_ENA, OUTPUT);
  pinMode(MOTOR_ENB, OUTPUT);

  // Initialize motor pins to LOW (initial state)
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_ENA, LOW);
  digitalWrite(MOTOR_ENB, LOW);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  // Initialize Blynk
  Blynk.begin(auth, ssid, password);
}

void loop() {
  Blynk.run();

  // Check if a car is detected by the PIR sensor
  if (digitalRead(PIR_PIN) == HIGH) {
    Serial.println("Car detected. Capturing image...");
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      return;
    }

    // Send image to OCR server
    String license_plate = sendImageToOcrServer(fb->buf, fb->len);
    esp_camera_fb_return(fb); // Return the frame buffer

    // Check if the license plate is on the allowed list
    if (isAllowed(license_plate)) {
      Serial.println("Access granted. Opening gate...");
      openGate();  // Open the gate
      digitalWrite(LIGHT_PIN, HIGH); // Turn on light indicator
      delay(5000);  // Keep the gate open for 5 seconds
      closeGate();  // Close the gate
      digitalWrite(LIGHT_PIN, LOW);  // Turn off the light indicator
    } else {
      Serial.println("Access denied.");
    }
  }

  delay(100);  // Small delay to avoid continuous looping
}

// Function to send image data to OCR server and get license plate
String sendImageToOcrServer(uint8_t * imageData, size_t len) {
  if (WiFi.status() == WL_CONNECTED) {  // Check if WiFi is connected
    HTTPClient http;
    http.begin("http://your-ocr-server-url.com/ocr");  // Replace with your OCR server URL
    http.addHeader("Content-Type", "application/octet-stream");

    int httpResponseCode = http.POST(imageData, len);
    String response = "";

    if (httpResponseCode > 0) {
      response = http.getString();  // Get the response from the server
      Serial.println("OCR Server Response: " + response);
    } else {
      Serial.println("Error sending image to OCR server: " + String(httpResponseCode));
    }
    
    http.end();  // Close connection
    return response;  // Return the server response
  }
  Serial.println("WiFi not connected.");
  return "";  // Return empty string if WiFi is not connected
}

// Function to open or close the gate using DC motor
void openGate() {
  digitalWrite(MOTOR_ENA, HIGH);  // Enable motor A
  digitalWrite(MOTOR_IN1, HIGH);  // Set direction to open
  digitalWrite(MOTOR_IN2, LOW);   // Opposite direction
  delay(calculateGateTime(true)); // Time in ms for the gate to open
  digitalWrite(MOTOR_ENA, LOW);   // Disable motor after opening
}

void closeGate() {
  digitalWrite(MOTOR_ENB, HIGH);  // Enable motor B
  digitalWrite(MOTOR_IN1, LOW);   // Set direction to close
  digitalWrite(MOTOR_IN2, HIGH);  // Opposite direction
  delay(calculateGateTime(false));  // Time in ms for the gate to close
  digitalWrite(MOTOR_ENB, LOW);   // Disable motor after closing
}

// Function to calculate the time required to open/close the gate
int calculateGateTime(bool opening) {
  return 3000;  // Return time in milliseconds (can adjust based on motor speed)
}

// Function to check if a license plate is allowed
bool isAllowed(String license_plate) {
  // Logic to check if the license plate is allowed (implement your own logic)
  return license_plate == "ABC123";  // Example logic; replace with your actual logic
}

// Blynk function to handle button presses
BLYNK_WRITE(V0) {
  if (param.asInt()) {  // If the button is pressed
    openGate();  // Open the gate
    digitalWrite(LIGHT_PIN, HIGH); // Turn on light indicator
    delay(5000);  // Keep the gate open for 5 seconds
    closeGate();  // Close the gate
    digitalWrite(LIGHT_PIN, LOW);  // Turn off the light indicator
  }
}

BLYNK_WRITE(V1) {
  if (param.asInt()) {  // If the button is pressed
    closeGate();  // Close the gate
    digitalWrite(LIGHT_PIN, LOW);  // Turn off the light indicator
  }
}
