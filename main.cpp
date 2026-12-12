#include "ConfigurableVisualStyle.h"
#include "MainMenu.h"
#include "SingleFileLogWriter.h"

int main() {
  MainMenu<ConfigurableVisualStyle, SingleFileLogWriter> menu;

  menu.Run();

  return 0;
}