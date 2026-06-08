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

  if (knopB.getSingleDebouncedPress())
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

void setup()
{
  display.init();
  tekenMenu();
}

void loop()
{
  leesKnoppen();
}