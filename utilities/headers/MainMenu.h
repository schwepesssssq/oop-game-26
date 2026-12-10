#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "GameSession.h"

class MainMenu {
 public:
  void Run();

 private:
  void PrintMenu() const;

  int ReadChoice() const;

  template <typename Generator, int LevelCount>
  void RunSession();
};

#endif