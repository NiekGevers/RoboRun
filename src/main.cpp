#include <Pololu3piPlus32U4.h>

using namespace Pololu3piPlus32U4;

OLED display;
ButtonA knopA;
ButtonB knopB;
ButtonC knopC;

char rij = 'A';
uint8_t col = 0;


char gekozenRij[4];
uint8_t gekozenCol[4];
uint8_t aantal = 0;

LineSensors lineSensors;
Motors motors;
Buzzer buzzer;

// --- Sensor ---
#define NUM_SENSORS 5
unsigned int lineSensorValues[NUM_SENSORS];

// --- PID ---
const int16_t PROPORTIONAL = 16;   // P = 1/4  (64/256)
const int16_t DERIVATIVE   = 64;  // D = 1    (256/256)
int16_t lastError = 0;

// --- Snelheid ---
const int16_t BASE_SPEED = 65;
const int16_t MAX_SPEED  = 65;
const int16_t MIN_SPEED  = 0;

const int THRESHOLD   = 600;


void calibrate()
{
  // Wacht op knop B, dan automatisch kalibreren
  while (!knopB.getSingleDebouncedPress());

  delay(1000);
  for (uint16_t i = 0; i < 80; i++)
  {
    if (i > 20 && i <= 60) motors.setSpeeds(-60,  60);
    else                    motors.setSpeeds( 60, -60);

    lineSensors.calibrate();
  }
  motors.setSpeeds(0, 0);
}

int16_t calculateError()
{
  int16_t position = lineSensors.readLineBlack(lineSensorValues);
  return position - 2000;
}

int16_t calculatePID(int16_t error)
{
  int16_t speedDifference = error * (int32_t)PROPORTIONAL / 256
                          + (error - lastError) * (int32_t)DERIVATIVE / 256;
  lastError = error;
  return speedDifference;
}

void setMotors(int16_t speedDifference)
{
  int16_t leftSpeed  = constrain(BASE_SPEED + speedDifference, MIN_SPEED, MAX_SPEED);
  int16_t rightSpeed = constrain(BASE_SPEED - speedDifference, MIN_SPEED, MAX_SPEED);
  motors.setSpeeds(leftSpeed, rightSpeed);
}



void tekenMenu()
{
  display.clear();
  display.setLayout11x4();

  display.gotoXY(0, 0);
  display.print("Rij:");
  display.print(rij);

  display.gotoXY(0, 1);
  display.print("Col:");
  display.print(col);


  for (uint8_t i = 0; i < 4; i++)
  {
    display.gotoXY(7, i);

    if (i < aantal)
    {
      display.print("[");
      display.print(gekozenRij[i]);
      display.print(gekozenCol[i]);
      display.print("]");
    }
    else
    {
      display.print("[__]");
    }
  }

  
}

void volgendeCoordinaat()
{
  col++;

  if (col > 4)
  {
    col = 0;
    rij++;

    if (rij > 'E')
    {
      rij = 'A';
    }
  }
}

void voegToe()
{
  if (aantal >= 4)
    return;

  // voorkom dubbele invoer
  for (uint8_t i = 0; i < aantal; i++)
  {
    if (gekozenRij[i] == rij && gekozenCol[i] == col)
    {
      return;
    }
  }

  gekozenRij[aantal] = rij;
  gekozenCol[aantal] = col;
  aantal++;
}

void verwijderLaatste()
{
  if (aantal > 0)
  {
    aantal--;
  }
}

void leesKnoppen()
{
  if (knopA.getSingleDebouncedPress())
  {
    volgendeCoordinaat();
    tekenMenu();
  }

  if (aantal < 4 && knopB.getSingleDebouncedPress())
  {
    voegToe();
    tekenMenu();
  }

  if (knopC.getSingleDebouncedPress())
  {
    verwijderLaatste();
    tekenMenu();
  }
}

void leesSensoren()
{
  lineSensors.readLineBlack(lineSensorValues);
}

bool isSplitsing() { return lineSensorValues[0] > THRESHOLD && lineSensorValues[4] > THRESHOLD; }
bool zietNiets()  { return lineSensorValues[0] < THRESHOLD && lineSensorValues[1] < THRESHOLD && lineSensorValues[2] < THRESHOLD && lineSensorValues[3] < THRESHOLD && lineSensorValues[4] < THRESHOLD; }

void rijVooruit(int ms)
{
  motors.setSpeeds(BASE_SPEED, BASE_SPEED);
  delay(ms);
}

void draaiLinks()
{
  motors.setSpeeds(-BASE_SPEED, BASE_SPEED);
  delay(300);  // pas aan tot hij precies 90 graden draait
}

void draaiOm()
{
  motors.setSpeeds(BASE_SPEED, -BASE_SPEED);
  delay(500);
}

void behandelSplitsing()
{
  rijVooruit(60);  // rij door zodat sensoren op splitsing staan
  draaiLinks();
}

int geenLijnTeller = 0;

void behandelDoodlopend()
{ 
  geenLijnTeller++;
  if (geenLijnTeller > 50) // pas aan: hoger = langer wachten
  {
    geenLijnTeller = 0;
    draaiOm();
  }
}


void setup()
{
  display.init();
  tekenMenu();
  while (true) {
    leesKnoppen();
    if (aantal == 4 && knopB.getSingleDebouncedPress()) break;  // start als vol + knop B
  }
  calibrate();
  buzzer.play("L16 cdegreg4");
  while (buzzer.isPlaying());
}

void loop()
{
  if (zietNiets())          behandelDoodlopend();
  else if (isSplitsing())   behandelSplitsing();
  else                      geenLijnTeller = 0;  // reset teller als hij lijn ziet
  int16_t error           = calculateError();
  int16_t speedDifference = calculatePID(error);
  setMotors(speedDifference);
}