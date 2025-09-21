#include <RotaryEncoder.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Pin definitions
const int pinCLK = 1;
const int pinDT  = 2;
const int pinSW  = 3;

// Rotary encoder (TWO03 = one tick per detent)
RotaryEncoder encoder(pinCLK, pinDT, RotaryEncoder::LatchMode::TWO03);
long lastPosition = 0;

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128
#define OLED_RESET    -1
Adafruit_SH1107 display(SCREEN_HEIGHT, SCREEN_WIDTH, &Wire);

// Game objects
int paddleX = 40;
const int paddleY = SCREEN_HEIGHT - 10;
const int paddleW = 40;
const int paddleH = 5;

int ballX = SCREEN_WIDTH / 2;
int ballY = SCREEN_HEIGHT / 2;
int ballDX = 2;
int ballDY = -2;
const int ballR = 3;

bool gameOver = false;

void resetGame() {
	paddleX = (SCREEN_WIDTH - paddleW) / 2;
	ballX = SCREEN_WIDTH / 2;
	ballY = SCREEN_HEIGHT / 2;
	ballDX = 2;
	ballDY = -2;
	gameOver = false;
	encoder.setPosition(0);   // reset encoder
	lastPosition = 0;
}

void drawGame() {
	display.clearDisplay();

	// Draw paddle
	display.fillRect(paddleX, paddleY, paddleW, paddleH, SH110X_WHITE);

	// Draw ball
	display.fillCircle(ballX, ballY, ballR, SH110X_WHITE);

	// Game over screen
	if (gameOver) {
		display.setTextSize(2);
		display.setCursor(10, SCREEN_HEIGHT / 2 - 10);
		display.println("Game Over!");
		display.setTextSize(1);
		display.setCursor(20, SCREEN_HEIGHT / 2 + 10);
		display.println("Press button");
	}

	display.display();
}

void setup() {
	Serial.begin(115200);
	pinMode(pinSW, INPUT_PULLUP);

	if (!display.begin(0x3C, true)) {
		Serial.println("SH1107 not found");
		for (;;);
	}
	display.clearDisplay();
	display.display();

	resetGame();
}

void loop() {
	// Update encoder
	encoder.tick();
	long pos = encoder.getPosition();

	// Move paddle on each detent
	if (pos != lastPosition) {
		if (pos > lastPosition) {
			// one detent right
			paddleX += 5;
		} else {
			// one detent left
			paddleX -= 5;
		}

		// Clamp to screen
		if (paddleX < 0) paddleX = 0;
		if (paddleX > SCREEN_WIDTH - paddleW) paddleX = SCREEN_WIDTH - paddleW;

		lastPosition = pos;
	}

	// Ball physics
	if (!gameOver) {
		ballX += ballDX;
		ballY += ballDY;

		// Bounce off walls
		if (ballX < ballR || ballX > SCREEN_WIDTH - ballR) ballDX = -ballDX;
		if (ballY < ballR) ballDY = -ballDY;

		// Paddle collision
		if (ballY >= paddleY - ballR &&
		    ballX >= paddleX &&
		    ballX <= paddleX + paddleW) {
			ballDY = -ballDY;
			ballY = paddleY - ballR;
		}

		// Game over if ball missed
		if (ballY > SCREEN_HEIGHT) {
			gameOver = true;
		}
	}

	// Button press → reset
	if (digitalRead(pinSW) == LOW) {
		delay(200); // debounce
		resetGame();
	}

	drawGame();
}
