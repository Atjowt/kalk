#include <stdio.h>
#include <raylib.h>
#include <raymath.h>
#include <string.h>
#include <ctype.h>

// #define COLOR_HEX(X) ((Color) { (X) >> 24 & 0xFF000000, (X) >> 16 & 0xFF0000,
// (X) >> 8 & 0xFF00, (X) & 0xFF })

#define COLOR_PRIMARY_0 (Color){234, 239, 228, 255}
#define COLOR_PRIMARY_1 (Color){203, 214, 190, 255}
#define COLOR_PRIMARY_2 (Color){163, 180, 145, 255}
#define COLOR_PRIMARY_3 (Color){130, 150, 107, 255}
#define COLOR_PRIMARY_4 (Color){98, 119, 73, 255}
#define COLOR_SECONDARY_0 (Color){186, 195, 192, 255}
#define COLOR_SECONDARY_1 (Color){137, 155, 150, 255}
#define COLOR_SECONDARY_2 (Color){104, 130, 123, 255}
#define COLOR_SECONDARY_3 (Color){77, 108, 100, 255}
#define COLOR_SECONDARY_4 (Color){53, 86, 77, 255}
#define COLOR_TERTIARY_0 (Color){255, 255, 244, 255}
#define COLOR_TERTIARY_1 (Color){236, 236, 210, 255}
#define COLOR_TERTIARY_2 (Color){198, 198, 159, 255}
#define COLOR_TERTIARY_3 (Color){165, 165, 118, 255}
#define COLOR_TERTIARY_4 (Color){131, 131, 81, 255}

#define BUTTON_ROWS 5
#define BUTTON_COLS 4

#define BASE_ELEMENT_PADDING 16

#define MAX_DIGITS 256

enum Button {
	BUTTON_NUM_0,
	BUTTON_NUM_1,
	BUTTON_NUM_2,
	BUTTON_NUM_3,
	BUTTON_NUM_4,
	BUTTON_NUM_5,
	BUTTON_NUM_6,
	BUTTON_NUM_7,
	BUTTON_NUM_8,
	BUTTON_NUM_9,
	BUTTON_BACK,
	BUTTON_CLEAR,
	BUTTON_PLUS,
	BUTTON_MINUS,
	BUTTON_MULTIPLY,
	BUTTON_DIVIDE,
	BUTTON_DOT,
	BUTTON_EQUALS,
	BUTTON_STORE,
	BUTTON_LOAD,
};

static const char* ButtonText[] = {
    [BUTTON_NUM_0] = "0",  [BUTTON_NUM_1] = "1", [BUTTON_NUM_2] = "2",
    [BUTTON_NUM_3] = "3",  [BUTTON_NUM_4] = "4", [BUTTON_NUM_5] = "5",
    [BUTTON_NUM_6] = "6",  [BUTTON_NUM_7] = "7", [BUTTON_NUM_8] = "8",
    [BUTTON_NUM_9] = "9",  [BUTTON_BACK] = "<",  [BUTTON_CLEAR] = "C",
    [BUTTON_PLUS] = "+",   [BUTTON_MINUS] = "-", [BUTTON_MULTIPLY] = "*",
    [BUTTON_DIVIDE] = "/", [BUTTON_DOT] = ".",   [BUTTON_EQUALS] = "=",
    [BUTTON_STORE] = "ST", [BUTTON_LOAD] = "LD",
};

static const enum Button ButtonLayout[BUTTON_ROWS][BUTTON_COLS] = {
    {BUTTON_CLEAR, BUTTON_STORE, BUTTON_LOAD, BUTTON_DIVIDE},
    {BUTTON_NUM_7, BUTTON_NUM_8, BUTTON_NUM_9, BUTTON_MULTIPLY},
    {BUTTON_NUM_4, BUTTON_NUM_5, BUTTON_NUM_6, BUTTON_MINUS},
    {BUTTON_NUM_1, BUTTON_NUM_2, BUTTON_NUM_3, BUTTON_PLUS},
    {BUTTON_NUM_0, BUTTON_DOT, BUTTON_BACK, BUTTON_EQUALS},
};

static bool TryWriteChar(char ch, char* buf, int* len) {
	if (*len < MAX_DIGITS) {
		buf[(*len)++] = ch;
		return true;
	}
	return false;
}

static double ParseNumber(const char** s) {
	double result = 0.0;
	double frac = 0.0;
	double divisor = 1.0;
	bool isFraction = false;
	while (**s && (isdigit(**s) || **s == '.')) {
		if (**s == '.') {
			isFraction = true;
			(*s)++;
			continue;
		}
		if (!isFraction) {
			result = result * 10.0 + (**s - '0');
		} else {
			frac = frac * 10.0 + (**s - '0');
			divisor *= 10.0;
		}
		(*s)++;
	}
	return result + frac / divisor;
}

static double ParseTerm(const char** s);
static double ParseExpr(const char** s);

static double ParseFactor(const char** s) {
	while (isspace(**s))
		(*s)++;
	if (**s == '(') {
		(*s)++;
		double val = ParseExpr(s);
		if (**s == ')')
			(*s)++;
		return val;
	}
	return ParseNumber(s);
}

static double ParseTerm(const char** s) {
	double val = ParseFactor(s);
	while (1) {
		while (isspace(**s))
			(*s)++;
		if (**s == '*') {
			(*s)++;
			val *= ParseFactor(s);
		} else if (**s == '/') {
			(*s)++;
			val /= ParseFactor(s);
		} else {
			break;
		}
	}
	return val;
}

static double ParseExpr(const char** s) {
	double val = ParseTerm(s);
	while (1) {
		while (isspace(**s))
			(*s)++;
		if (**s == '+') {
			(*s)++;
			val += ParseTerm(s);
		} else if (**s == '-') {
			(*s)++;
			val -= ParseTerm(s);
		} else {
			break;
		}
	}
	return val;
}

int main(void) {
	SetTargetFPS(0);
	SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI |
		FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_TOPMOST |
		FLAG_WINDOW_UNDECORATED);
	InitWindow(360, 480, "GUI");
	// SetWindowMinSize(360, 480);
	Font font = GetFontDefault();
	float buttonTimeSinceDown[BUTTON_ROWS][BUTTON_COLS] = {0.0};
	float buttonTimeSinceHovered[BUTTON_ROWS][BUTTON_COLS] = {0.0};
	char textBuffer[MAX_DIGITS + 1] = {0};
	int textLength = 0;
	char userStore[MAX_DIGITS + 1] = {0};
	int userStoreLength = 0;
	while (!WindowShouldClose()) {
		float deltaTime = GetFrameTime();
		for (int y = 0; y < BUTTON_ROWS; y++) {
			for (int x = 0; x < BUTTON_COLS; x++) {
				buttonTimeSinceDown[y][x] += deltaTime;
				buttonTimeSinceHovered[y][x] += deltaTime;
			}
		}
		float mouseX = GetMouseX();
		float mouseY = GetMouseY();
		BeginDrawing();
		Color backColor = COLOR_SECONDARY_2;
		ClearBackground(backColor);
		float screenWidth = GetScreenWidth();
		float screenHeight = GetScreenHeight();
		float elementPadding =
		    fminf(fminf(BASE_ELEMENT_PADDING, 0.05f * screenWidth),
		          0.05f * screenHeight);
		float displayWidth = screenWidth - 2 * elementPadding;
		float displayHeight = 0.2 * screenHeight;
		float displayX = elementPadding;
		float displayY = elementPadding;
		DrawRectangle(displayX, displayY, displayWidth, displayHeight,
		              COLOR_PRIMARY_2);
		float buttonpadX = displayX;
		float buttonpadY = displayY + displayHeight + elementPadding;
		float buttonpadWidth = displayWidth;
		float buttonpadHeight =
		    screenHeight - displayHeight - 3 * elementPadding;
		float buttonWidth =
		    (buttonpadWidth - (BUTTON_COLS + 1) * elementPadding) /
		    (float)BUTTON_COLS;
		float buttonHeight =
		    (buttonpadHeight - (BUTTON_ROWS + 1) * elementPadding) /
		    (float)BUTTON_ROWS;
		const char* displayText = TextFormat("%.*s_", textLength, textBuffer);
		float displayTextFontSize =
		    0.5f * fminf(displayWidth * 0.5f, displayHeight);
		float displayTextSpacing =
		    0.1f * fminf(displayWidth * 0.2f, displayHeight);
		Vector2 displayTextSize = MeasureTextEx(
		    font, displayText, displayTextFontSize, displayTextSpacing);
		float displayTextX =
		    displayX + displayWidth - elementPadding - displayTextSize.x;
		float displayTextY =
		    displayY + 0.5f * (displayHeight - displayTextSize.y);
		Vector2 displayTextPos = {displayTextX, displayTextY};
		// DrawRectangle(displayTextX, displayTextY, displayTextSize.x,
		// displayTextSize.y, COLOR_SECONDARY_1);
		DrawTextEx(font, displayText, displayTextPos, displayTextFontSize,
		           displayTextSpacing, COLOR_SECONDARY_3);
		DrawRectangle(0, displayY, displayX, displayHeight, backColor);
		DrawRectangle(buttonpadX, buttonpadY, buttonpadWidth, buttonpadHeight,
		              COLOR_SECONDARY_1);
		for (int y = 0; y < BUTTON_ROWS; y++) {
			float buttonY = buttonpadY + elementPadding +
			                y * (buttonHeight + elementPadding);
			for (int x = 0; x < BUTTON_COLS; x++) {
				float buttonX = buttonpadX + elementPadding +
				                x * (buttonWidth + elementPadding);
				const char* buttonText = ButtonText[ButtonLayout[y][x]];
				if (buttonX <= mouseX && mouseX <= buttonX + buttonWidth &&
				    buttonY <= mouseY && mouseY <= buttonY + buttonHeight) {
					buttonTimeSinceHovered[y][x] = 0.0;
					if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
						buttonTimeSinceDown[y][x] = 0.0;
					}
					if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
						printf("Pressed %s\n", buttonText);
						enum Button buttonId = ButtonLayout[y][x];
						switch (buttonId) {
							case BUTTON_CLEAR:
								for (int i = 0; i < sizeof(textBuffer); i++) {
									textBuffer[i] = '\0';
								}
								textLength = 0;
								break;
							case BUTTON_PLUS:
								TryWriteChar('+', textBuffer, &textLength);
								break;
							case BUTTON_MINUS:
								TryWriteChar('-', textBuffer, &textLength);
								break;
							case BUTTON_MULTIPLY:
								TryWriteChar('*', textBuffer, &textLength);
								break;
							case BUTTON_DIVIDE:
								TryWriteChar('/', textBuffer, &textLength);
								break;
							case BUTTON_DOT:
								TryWriteChar('.', textBuffer, &textLength);
								break;
							case BUTTON_BACK:
								if (textLength > 0) {
									textBuffer[--textLength] = '\0';
								}
								break;
							case BUTTON_NUM_0:
							case BUTTON_NUM_1:
							case BUTTON_NUM_2:
							case BUTTON_NUM_3:
							case BUTTON_NUM_4:
							case BUTTON_NUM_5:
							case BUTTON_NUM_6:
							case BUTTON_NUM_7:
							case BUTTON_NUM_8:
							case BUTTON_NUM_9:
								TryWriteChar(buttonId - BUTTON_NUM_0 + '0',
								             textBuffer, &textLength);
								break;
							case BUTTON_EQUALS: {
								const char* s = textBuffer;
								double res = ParseExpr(&s);
								for (int i = 0; i < sizeof(textBuffer); i++) {
									textBuffer[i] = '\0';
								}
								textLength =
								    snprintf(textBuffer, MAX_DIGITS, "%f", res);
							} break;
							case BUTTON_STORE: {
								for (int i = 0; i < sizeof(textBuffer); i++) {
									userStore[i] = textBuffer[i];
								}
								userStoreLength = textLength;
							} break;
							case BUTTON_LOAD: {
								for (int i = 0; i < sizeof(userStore); i++) {
									textBuffer[i] = userStore[i];
								}
								textLength = userStoreLength;
							} break;
						}
					}
				}
				Color buttonColor = ColorBrightness(
				    COLOR_SECONDARY_2,
				    0.4f * Clamp(4 * buttonTimeSinceDown[y][x], 0, 1));
				buttonColor = ColorBrightness(
				    buttonColor,
				    -0.4 * Clamp(8 * buttonTimeSinceHovered[y][x], 0, 1));
				DrawRectangle(buttonX, buttonY, buttonWidth, buttonHeight,
				              buttonColor);
				float buttonTextFontSize =
				    fminf(buttonWidth / strlen(buttonText), buttonHeight);
				float buttonTextSpacing =
				    0.1f * fminf(buttonWidth, buttonHeight);
				Vector2 buttonTextSize = MeasureTextEx(
				    font, buttonText, buttonTextFontSize, buttonTextSpacing);
				float buttonTextX =
				    buttonX + 0.5f * (buttonWidth - buttonTextSize.x);
				float buttonTextY =
				    buttonY + 0.5f * (buttonHeight - buttonTextSize.y);
				Vector2 buttonTextPos = {buttonTextX, buttonTextY};
				DrawTextEx(font, buttonText, buttonTextPos, buttonTextFontSize,
				           buttonTextSpacing, COLOR_PRIMARY_0);
			}
		}
		EndDrawing();
	}
	return 0;
}
