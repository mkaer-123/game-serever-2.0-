#include <WiFiS3.h>

// Wi-Fi credentials
const char* ssid = "Your_SSID";           // Replace with your Wi-Fi SSID
const char* password = "Your_PASSWORD";   // Replace with your Wi-Fi password

// Server ports
WiFiServer gameServer(1234); // Game server port
WiFiServer dnsServer(53);    // DNS server port

// Game server variables
int secretNumber;            // Secret number for the game
bool gameInProgress = false; // Game progress flag

void setup() {
  // Start Serial for monitoring
  Serial.begin(115200);
  delay(100);

  // Connect to Wi-Fi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting...");
  }

  // Wi-Fi connected successfully
  Serial.println("WiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Start the servers
  gameServer.begin();
  dnsServer.begin();

  Serial.println("Game server and DNS server are running.");
  startNewGame(); // Start a new game
}

void loop() {
  // Handle Game Server
  WiFiClient gameClient = gameServer.available();
  if (gameClient) {
    Serial.println("New client connected to the game server.");
    handleGameServer(gameClient);
  }

  // Handle DNS Server
  WiFiClient dnsClient = dnsServer.available();
  if (dnsClient) {
    Serial.println("New DNS request received.");
    handleDNSServer(dnsClient);
  }
}

// -----------------------------
// Game Server Logic
// -----------------------------
void startNewGame() {
  // Generate a new secret number for the game
  secretNumber = random(1, 100); // Random number between 1 and 100
  gameInProgress = true;
  Serial.println("A new game has started! Secret number generated.");
}

void handleGameServer(WiFiClient& client) {
  // Introduce the game to the client
  client.println("[Game Server] Welcome to Guess the Number!");
  client.println("The secret number is between 1 and 100.");
  client.println("Type your guess:");

  while (client.connected()) {
    if (client.available()) {
      String guess = client.readStringUntil('\n');
      guess.trim(); // Remove extra whitespaces

      if (gameInProgress) {
        int guessedNumber = guess.toInt(); // Convert guess to integer

        // Validate and process the guess
        if (guessedNumber == secretNumber) {
          client.println("[Game Server] Congratulations! You guessed the number.");
          client.println("Starting a new game...");
          startNewGame(); // Restart game
          break;
        } else if (guessedNumber > secretNumber) {
          client.println("[Game Server] Too high! Try again.");
        } else {
          client.println("[Game Server] Too low! Try again.");
        }
      } else {
        client.println("[Game Server] The game is not active.");
      }
    }
  }

  client.stop();
  Serial.println("Client disconnected from the game server.");
}

// -----------------------------
// DNS Server Logic
// -----------------------------
void handleDNSServer(WiFiClient& client) {
  // DNS request handling
  byte request[512]; // Buffer for DNS request
  int len = client.available();
  
  if (len > 0 && len <= 512) {
    client.read(request, len); // Read the query into the buffer
    Serial.println("DNS query received.");

    // Create a simplified DNS response with a fixed IP (192.168.1.100)
    byte response[] = {
      request[0], request[1], // Copy transaction ID
      0x81, 0x80,             // Flags: Standard Query Response, No Error
      0x00, 0x01,             // Questions: 1
      0x00, 0x01,             // Answer RRs: 1
      0x00, 0x00,             // Authority RRs: 0
      0x00, 0x00,             // Additional RRs: 0
      0xC0, 0x0C,             // Pointer to Query Name (compressed)
      0x00, 0x01,             // Type: A (Host Address)
      0x00, 0x01,             // Class: IN (Internet)
      0x00, 0x00, 0x00, 0x3C, // TTL: 60 seconds
      0x00, 0x04,             // Length: 4 bytes (IPv4 address)
      192, 168, 1, 100        // Resolved IP: 192.168.1.100
    };

    // Send the response to the client
    client.write(response, sizeof(response));
    client.stop();
    Serial.println("DNS response sent: 192.168.1.100");
  } else {
    Serial.println("Invalid or oversized DNS request.");
  }
}