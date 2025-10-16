#include <MemoryFree.h>
#include <Wire.h>
#include <Adafruit_RGBLCDShield.h>
#include <utility/Adafruit_MCP23017.h>
#include <EEPROM.h>

Adafruit_RGBLCDShield lcd = Adafruit_RGBLCDShield();

#define MAX_EMPLOYEES 35

#define REFRESH_RATE_MILLIS 100

#define EMPLOYEE_MEMORY 27

byte upArrow[] = {
  B00100,
  B01110,
  B11111,
  B00100,
  B00100,
  B00100,
  B00100,
  B00000
};

byte downArrow[] = {
  B00000,
  B00100,
  B00100,
  B00100,
  B00100,
  B11111,
  B01110,
  B00100
};


struct employee
{
  long id;
  char grade;
  char title[17];
  long salary = 0;
  uint8_t pension = 0;
};

struct employeeList
{
  employee internalArray[MAX_EMPLOYEES];
  uint8_t count = 0;
};

employeeList employees;

enum states{
  syncing,
  selectMode,
  main
};

states state = syncing;
bool syncingROM = false;

long timer = 0;
long timer2 = 0;
long scrollTimer = 0;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  lcd.begin(16,2);
  lcd.createChar(0, downArrow);
  lcd.createChar(1, upArrow);
  //Serial.println(sizeof(lcd));
}


inline void printArr(char chars[], uint8_t l, bool ln)
{
  for(uint8_t i = 0; i < l; i++)
  {
    if((uint8_t)chars[i] != 0)
    {
      Serial.write(chars[i]);
    }else{
      if(ln)
      {
        Serial.println();
      }
      return;
    }
  }
  if(ln){
    Serial.println();
  }
}

uint8_t position[2] = {};
uint8_t sideMenuIndex = 0;

/*inline void writeToScreen(char c, int x, int y)
{
  if((x > 16 || x < 1) && false)
  {
    return;
  }else{
    lcd.setCursor(x,y);
    lcd.write(c);
  }
}*/

uint8_t toDisplay[MAX_EMPLOYEES] = {};
uint8_t toDisplayCount = 0;

void displayToLCD()
{
  char* title = employees.internalArray[toDisplay[position[1]]].title;

  for(uint8_t i = position[0]; i < position[0] + 7;i++)
  {
    if(title[i] == 0)
    {
      lcd.setCursor(9 + i - position[0], 1);
      lcd.write(' ');
      lcd.setCursor(10 + i - position[0], 1);
      lcd.write(' ');
      lcd.setCursor(11 + i - position[0], 1);
      lcd.write(' ');
      lcd.setCursor(12 + i - position[0], 1);
      lcd.write(' ');
      break;
    }else{
      lcd.setCursor(i + 9 - position[0], 1);
      lcd.write(title[i]);
    }
  }
  
  lcd.setCursor(1, 0);
  lcd.write(employees.internalArray[toDisplay[position[1]]].grade);

  lcd.setCursor(2,0);
  lcd.write(' ');
  lcd.setCursor(7,0);
  lcd.write(' ');
  lcd.setCursor(3,0);
  lcd.write(' ');

  if(employees.internalArray[toDisplay[position[1]]].pension == 1)
  {
    lcd.setBacklight(2);
    
  }else{
    lcd.setCursor(3, 0);
    lcd.setBacklight(1);
    lcd.write('N');
  }
  lcd.setCursor(4, 0);
  lcd.print("PEN");

  char sal[7] = {};
  switch(sideMenuIndex)
  {
    case 2:
    {
      //MONTHLY WAGE
      longToCharArr(employees.internalArray[toDisplay[position[1]]].salary / 12, sal);
      break;
    }
    case 3:
    {
      //TAX DISPLAY
      long taxContribution = 0;
      long storeSalary = employees.internalArray[toDisplay[position[1]]].salary;
      if(storeSalary > 12514000)
      {
        taxContribution += (storeSalary - 12514000) * 0.45;
        storeSalary = 12514000;
      }
      if(storeSalary > 5027100)
      {
        taxContribution += (storeSalary - 5027100) * 0.4;
        storeSalary = 5027100;
      }
      
      if(storeSalary > 1257100)
      {
        taxContribution += (storeSalary - 1257100) * 0.2;
      }
      longToCharArr(taxContribution, sal);
      break;
    }
    case 4:
    {
      //PENSION PAYMENT DISPLAY
      longToCharArr(0.061 * (employees.internalArray[toDisplay[position[1]]].salary / 12), sal);
      break;
    }
    default:
    {
      longToCharArr(employees.internalArray[toDisplay[position[1]]].salary, sal);
    }
  }
  
  for(uint8_t i = 0; i < 5; i++)
  {
    lcd.setCursor(i + 8,0);
    lcd.write(sal[i]);
    //writeToScreen(sal[i], i + 8, 0);
  }
  lcd.setCursor(13, 0);
  lcd.write('.');
  //writeToScreen('.', 13, 0);
  for(uint8_t i = 14; i < 16;i++)
  {
    lcd.setCursor(i, 0);
    lcd.write(sal[i - 9]);
  }

  char idArr[7] = {};
  longToCharArr(employees.internalArray[toDisplay[position[1]]].id, idArr);
  for(uint8_t i = 0; i < 7; i++)
  {
    lcd.setCursor(i+1, 1);
    lcd.write(idArr[i]);
  }

  lcd.setCursor(0,0);
  if(position[1] != 0)
  {
    lcd.write(1);
  }else{
    lcd.write(' ');
  }
  
  lcd.setCursor(0, 1);
  if(position[1] != toDisplayCount -1)
  {
    lcd.write(0);
  }else{
    lcd.write(' ');
  }
  
}

void pickDisplay()
{
  toDisplayCount = 0;
  if(sideMenuIndex == 1 || sideMenuIndex == 4)
  {
    for(uint8_t i = 0; i < employees.count; i++)
    {
      if(employees.internalArray[i].pension > 0)
      {
        toDisplay[toDisplayCount] = i;
        toDisplayCount++;
      }
    }
  }else{
    for(uint8_t i = 0; i < employees.count; i++)
    {
      toDisplay[i] = i;
    }
    toDisplayCount = employees.count;
  }
}

void longToCharArr(long input, char *output)
{
  const int8_t expectedLength = 7;
  for(int8_t i = expectedLength - 1; i >= 0; i--)
  {
    output[i] = (char)(((input % longPow(expectedLength - i, 10)) / longPow(expectedLength - i - 1, 10)) + 48);
    input -= (input % longPow(expectedLength - i, 10));
  }
}
uint8_t buttons;
void loop() 
{
  buttons = lcd.readButtons();
  switch(state)
  {
    case syncing:
    {
      lcd.setBacklight(3);
      if(millis() - timer > 2000)
      {
        Serial.println('R');
        timer = millis();
      }
      if(Serial.available() > 0)
      {
        String received = Serial.readString();
        uint8_t l = received.length();

        for(uint8_t i = 0; i < l; i++)
        {
          if(received[i] == '\n' || received[i] == '\r')
          {
            Serial.print(F("ERROR: No new line or carriage return characters allowed\n"));
            break;
          }
        }
        //Serial.println(l);
        //Serial.println(received);
        String beg = F("BEGIN");
        char syncPhrase[10] = {};
        for(uint8_t i = 0; i < 10; i++)
        {
          syncPhrase[i] = EEPROM.read(1 + i);
        }
        //Serial.print(F("DEBUG: "));
        //printArr(syncPhrase, 10, true);
        if(syncPhrase[0] == 0)
        {
          if(received == beg)
          {
            state = main;
            Serial.println(F("UDCHARS,FREERAM,SCROLL,EEPROM,HCL"));
          }
        }
        else{
          bool isPhrase = true;
          for(uint8_t i = 0; i < 10; i++)
          {
            if(syncPhrase[i] == 0)
            {
              if(received.length() != i)
              {
                isPhrase = false;
              }
              break;
            }else if(syncPhrase[i] != received[i]){
              isPhrase = false;
            }
          }
          if(isPhrase)
          {
            loadROM();
            state = main;
            Serial.println(F("UDCHARS,FREERAM,SCROLL,EEPROM,HCL"));
          }
        }
        clearSerial();
      }
      break;
    }
    case main:
    {
      if(timer < millis())
      {
        //Serial.println(syncingROM);
        if(toDisplayCount == 0 || employees.count == 0)
        {
          lcd.setBacklight(7);
        }

        if(employees.count > 0)
        {
          pickDisplay();
          if(position[1] >= toDisplayCount)
          {
            position[1] = toDisplayCount - 1;
          }

          uint8_t titleLength = 0;

          for(int i = 0; i < 17; i++)
          {
            if(employees.internalArray[toDisplay[position[1]]].title[i] == 0)
            {
              break;
            }
            titleLength++;
          }

          if(scrollTimer < millis()){
            if(position[0] < titleLength - 7)
            {
              position[0]++;
            }else{
              position[0] = 0;
            }
            scrollTimer = millis() + 500;
          }

          if(toDisplayCount == 0)
          {
            //lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print(F("NO MATCHIN ACC"));
          }else{
            displayToLCD();
          }
          //displayValues();
        }
        
        timer = millis() + REFRESH_RATE_MILLIS;
      }

      if(timer2 < millis())
      {
        if(buttons & BUTTON_UP)
        {
          if(position[1] != 0)
          {
            position[1]--;
            timer2 = millis() + 500;
          }
        }else if(buttons & BUTTON_DOWN)
        {
          if(position[1] != toDisplayCount - 1)
          {
            position[1]++;
            timer2 = millis() + 500;
          }
        }else if(buttons & BUTTON_RIGHT)
        {
          sideMenuIndex++;
          if(sideMenuIndex > 4)
          {
            sideMenuIndex = 0;
          }
          timer2 = millis() + 500;
          lcd.clear();
        }else if(buttons & BUTTON_LEFT)
        {
          sideMenuIndex--;
          if(sideMenuIndex > 100)
          {
            sideMenuIndex = 4;
          }
          timer2 = millis() + 500;
          lcd.clear();
        }
        //Serial.println(sideMenuIndex);
      }

      if(buttons & BUTTON_SELECT)
      {
        state = selectMode;
      }

      if(Serial.available() > 0)
      {
        interpretCommand(Serial.readString());
      }
      break;
    }
    case selectMode:
      if(buttons & BUTTON_SELECT && timer  < millis())
      {
        lcd.clear();
        lcd.setBacklight(5);
        lcd.setCursor(0, 0);
        lcd.print(F("F421230"));
        lcd.setCursor(0, 1);
        lcd.print(freeMemory());
        timer = millis() + REFRESH_RATE_MILLIS;
      }else if(!(buttons & BUTTON_SELECT)){
        state = main;
        lcd.clear();
      }
      if(Serial.available() > 0)
      {
        interpretCommand(Serial.readString());
      }
      break;
  }
}

void interpretCommand(String input)
{
  String innitialCommand = "   ";

  for(uint8_t i = 0; i < 3; i++)
  {
    innitialCommand[i] = input[i];
  }

  if(innitialCommand == F("ADD"))
  {
    if(input[3] == '-' && input[11] == '-' && input[13] == '-' && input.length() < 32 && input.length() > 16)
    {
      add(input);
    }else{
      //Serial.println(input);
      Serial.println(F("ERROR: This is not a valid ADD command"));
    }
  }
  else if(innitialCommand == F("PST"))
  {
    if(input[3] == '-' && input[11] == '-')
    {
      pensionChange(input);
    }else{
      Serial.println(F("ERROR: This is not a valid PST command"));
    }
  }else if(innitialCommand == F("GRD"))
  {
    if(input[3] == '-' && input[11] == '-')
    {
      gradeChange(input);
    }else{
      Serial.println(F("ERROR: This is not a valid GRD command"));
    }
    
  }else if(innitialCommand == F("SAL"))
  {
    if(input[3] == '-' && input[11] == '-')// && input[17] )&& input.length() == 20)
    {
      salaryChange(input);
    }else{
      Serial.println(F("ERROR: This is not a valid SAL command"));
    }
  }else if(innitialCommand == F("CJT"))
  {
    if(input[3] == '-' && input[11] == '-')
    {
      titleChange(input);
    }else{
      Serial.println(F("ERROR: This is not a valid CJT command"));
    }
  }else if(innitialCommand == F("DEL"))
  {
    if(input[3] == '-')
    {
      deleteAccount(input);
      syncROM(-1);
    }else{
      Serial.println(F("ERROR: This is not a valid DEL command"));
    }
  }else if(innitialCommand == F("ROM"))
  {
    if(input[3] == '-' && input.length() <= 14 && input.length() > 5)
    {
      syncCommand(input);
    }else{
      Serial.println(F("ERROR: This is not a valid ROM command"));
    }
  /*}else if(syncCommand == F("CLR"))
  {
    clearROM();*/
  }else{
    Serial.println(F("ERROR: This isn't a recogsided command"));
  }
}

void syncCommand(String command)
{
  if(syncingROM)
  {
    char syncPhrase[10] = {};
    for(uint8_t i = 0; i < 10; i++)
    {
      syncPhrase[i] = EEPROM.read(1 + i);
    }

    for(uint8_t i = 0; i < 10; i++)
    {
      if(syncPhrase[i] == 0)
      {
        if(command.length() - 4 != i)
        {
          Serial.println(F("ERROR: Not the write sync phrase"));
          return;
        }
        break;
      }else if(syncPhrase[i] != command[i + 4]){
        Serial.println(F("ERROR: Not the write sync phrase"));
        return;
      }
    }
    syncingROM = false;
    clearROM();
    return;
  }else{
    for(int i = 0; i < command.length() - 4; i++)
    {
      if((command[i + 4] < 65) || (command[i + 4] > 90 && command[i + 4] < 97) || (command[i + 4] > 122))
      {
        Serial.println(F("ERROR: Invalid characters in sync phrase"));
        return;
      }
    }
    syncingROM = true;
    //clearROM();

    syncROM(-1);
    for(int i = 0; i < command.length() - 4; i++)
    {
      EEPROM.write(1 + i, command[i + 4]);
    }
  }
}


void syncROM(int syncIndex)
{
  if(syncingROM)
  {
    if(syncIndex < 0)
    {
      EEPROM.write(0, employees.count);
      
      for(int i = 0; i < employees.count;i++)
      {
        storeROMLong(11 + EMPLOYEE_MEMORY * i, employees.internalArray[i].id);
        EEPROM.write(15 + EMPLOYEE_MEMORY * i, employees.internalArray[i].grade);
        for(uint8_t c = 0; c < 17; c++)
        {
          EEPROM.write(16 + c + EMPLOYEE_MEMORY * i, employees.internalArray[i].title[c]);
        }
        storeROMLong(33 + EMPLOYEE_MEMORY * i, employees.internalArray[i].salary);
        EEPROM.write(37 + EMPLOYEE_MEMORY * i, employees.internalArray[i].pension);
      }
    }else{
      storeROMLong(11 + EMPLOYEE_MEMORY * syncIndex, employees.internalArray[syncIndex].id);
      EEPROM.write(15 + EMPLOYEE_MEMORY * syncIndex, employees.internalArray[syncIndex].grade);
      for(uint8_t c = 0; c < 17; c++)
      {
        EEPROM.write(16 + c + EMPLOYEE_MEMORY * syncIndex, employees.internalArray[syncIndex].title[c]);
      }
      storeROMLong(33 + EMPLOYEE_MEMORY * syncIndex, employees.internalArray[syncIndex].salary);
      EEPROM.write(37 + EMPLOYEE_MEMORY * syncIndex, employees.internalArray[syncIndex].pension);
    }
  }

 // Serial.println(employees.count);
}

void loadROM()
{
  syncingROM = true;
  employees.count = EEPROM.read(0);
  for(uint8_t i = 0; i < employees.count; i++)
  {
    employees.internalArray[i].id = loadROMlong(11 + EMPLOYEE_MEMORY * i);
    employees.internalArray[i].grade = EEPROM.read(15 + EMPLOYEE_MEMORY * i);
    for(uint8_t c = 0; c < 17; c++)
    {
      employees.internalArray[i].title[c] = EEPROM.read(16 + c + EMPLOYEE_MEMORY * i);
    }
    employees.internalArray[i].salary = loadROMlong(33 + EMPLOYEE_MEMORY * i);
    employees.internalArray[i].pension = EEPROM.read(37 + EMPLOYEE_MEMORY * i);
  }
  //Serial.println(employees.count);
}

void clearROM()
{
  for(int i = 0; i < 1023; i++)
  {
    EEPROM.write(i, 0);
  }
}

long loadROMlong(int address)
{
  long toReturn = 0;
  for(uint8_t byteNo = 0; byteNo < 4; byteNo++)
  {
    uint8_t byte = EEPROM.read(address + byteNo);
    for(uint8_t bitNo = 0; bitNo < 8; bitNo++)
    {
      if(longPow(bitNo, 2) & byte)
      {
        //Serial.println(bitNo + byteNo * 8);
        toReturn += longPow(bitNo + (3 - byteNo) * 8, 2);
      }
      //Serial.println(longPow(bitNo + byteNo * 8, 2));
    }
    //Serial.println(byte);
  }
  //Serial.println(toReturn);
  return toReturn;
}

void storeROMLong(int address, long toStore)
{
  for(uint8_t byteNo = 0; byteNo < 4; byteNo++)
  {
    uint8_t byte = 0;
    for(uint8_t bitNo = 0; bitNo < 8; bitNo++)
    {
      if(longPow(bitNo + byteNo * 8, 2) & toStore)
      {
        //Serial.println(bitNo + byteNo * 8);
        byte += longPow(bitNo, 2);
      }
      //Serial.println(longPow(bitNo + byteNo * 8, 2));
    }
    EEPROM.write(address + (3 - byteNo), byte);
    //Serial.println(byte);
  }
}


void add(String command){
  long id = 0;

  id = extractID(command);
  if(id == -1)
  {
    return;
  }
  uint8_t i;
  if(searchEmployees(id, &i))
  {
    Serial.println(F("ERROR: There is already a job with this ID"));
    return;
  }

  char grade = command[12];

  if((uint8_t)grade < 48 || (uint8_t)grade > 57)
  {
    Serial.println(F("ERROR: The grade is not valid"));
    return;
  }

  char title[17];

  if(command.length() - 13 < 3)

  {
    Serial.println(F("The title is too short"));
  }
  for(uint8_t i = 0; i < command.length() - 13; i++)
  {
    if((((uint8_t)command[i + 14] > 47 && (uint8_t)command[i + 14] < 58 )|| command[i + 14] == '.' || command[i + 14] == ' ' || command[i + 14] == '_' || ((uint8_t)command[i + 14] > 64 && (uint8_t)command[i + 14] < 91) || ((uint8_t)command[i + 14] > 60 && (uint8_t)command[i + 14] < 123)) && i < command.length())
    {
      title[i] = command[i + 14];
    }else if(i + 14 >= command.length()){
      title[i] = 0;
    }else{
      Serial.println(F("ERROR: The title must be made of recognised characters"));
      //Serial.println(command[i]);
      return;
    }
  }
  if(command.length() < 31)
  {
    title[command.length() - 14] = 0;
  }

  //Serial.println(id);
  //for(int i = 0; i < 7; i++)
  //{
  //  Serial.write(id[i]);
  //}
  //Serial.println();
  //Serial.println(grade);
  //Serial.println(title);

  

  if(employees.count == MAX_EMPLOYEES)
  {
    Serial.println(F("The list of employees is full, sorry"));
    return;
  }
  //ptr = (employee*)malloc(EMPLOYEE_MEMORY);

  //ptr->id = id;
  //assignArray(ptr->id, id, 7);
  //prt->salary = "00000.00";
  //assignArray(ptr->salary, "00000.00", 8);
  //ptr->title = title;


  bool isGreatestID = true;

  for(uint8_t i = 0; i < employees.count;i++)
  {
    if(employees.internalArray[i].id > id)
    {
      for(uint8_t j = employees.count; j > i; j--)
      {
        employees.internalArray[j] = employees.internalArray[j - 1];
      }
      isGreatestID = false;
      employees.internalArray[i].id = id;
      assignArray(employees.internalArray[i].title, title, 17);
      employees.internalArray[i].grade = grade;
      employees.internalArray[i].salary = 0;
      employees.internalArray[i].pension = 0;
      //employees.internalArray[i] = ptr;
      break;
    }
  }
  if(isGreatestID)
  {
    //employees.internalArray[employees.count] = ptr;
    assignArray(employees.internalArray[employees.count].title, title, 17);
    employees.internalArray[employees.count].grade = grade;
    employees.internalArray[employees.count].salary = 0;
    employees.internalArray[employees.count].pension = 0;
    employees.internalArray[employees.count].id = id;
  }

  employees.count++;
  syncROM(-1);
}

void pensionChange(String command){
  
  char s[] = "PEN";
  uint8_t pen = 0;
  if(command[12] == 'N'){
    for(uint8_t i = 1; i < 4;i++)
    {
      if(command[i + 12] != s[i - 1])
      {
        Serial.println(F("ERROR: Not a valid pension expression: Should be \'NPEN\' or \'PEN\'."));
        return;
      }
    }
    pen = 0;
  }else{
    for(uint8_t i = 0; i < 3;i++)
    {
      if(command[i + 12] != s[i])
      {
        Serial.println(F("ERROR: Not a valid pension expression: Should be \'NPEN\' or \'PEN\'."));
        return;
      }
    }
    pen = 1;
  }
  long id;

  id = extractID(command);
  if(id == -1)
  {
    return;
  }
  uint8_t i;
  if(searchEmployees(id, &i))
  {
    employees.internalArray[i].pension = pen;
    syncROM(i);
  }else{
    Serial.println(F("ERROR: This ID doesn't exist"));
  }
}

void gradeChange(String command){
  char grade = '0';
  long id;

  grade = command[12];

  if((uint8_t)command[12] < 48 || (uint8_t)command[12] > 57)
  {
    Serial.println(F("ERROR: The grade must be a number"));
    return false;
  }

  id = extractID(command);
  if(id == -1)
  {
    return;
  }
  uint8_t i;
  if(searchEmployees(id, &i))
  {
    employees.internalArray[i].grade = grade;
    syncROM(i);
  }else{
    Serial.println(F("ERROR: This ID doesn't exist"));
  }
}

void salaryChange(String command){
  long id = 0;

  id = extractID(command);
  if(id == -1){
    return;
  }

  char strSalary[8] = {};
  uint8_t decimalPosition = command.length() - 12;
  for(uint8_t i = 0; i < command.length() - 12; i++)
  {
    if(((uint8_t)command[i + 12] > 47 && (uint8_t)command[i + 12] < 58 ))
    {
      strSalary[i] = command[i+12];
    }else if((i + 12 >= command.length() - 3 && i + 12 != command.length() - 1 && command[i + 12] == '.'))
    {
      strSalary[i] = command[i+12];
      decimalPosition = i;
    }else{
      Serial.println(F("ERROR: Only numbers and the . character allowed"));
      return;
    }
  }

  //Serial.println(strSalary);

  long salary = 0;
  //uint8_t powerCounter = 6;
  for(uint8_t i = 0; i < command.length() - 12; i++)
  {
    if(i < decimalPosition)
    {
      salary += longPow(decimalPosition - i + 1, 10) * ((uint8_t)strSalary[i] - 48);
      //Serial.println(longPow(decimalPosition - i + 1, 10) * ((uint8_t)strSalary[i] - 48));
      //powerCounter--;
    }else if(i > decimalPosition && i - decimalPosition < 3){
      salary += longPow(decimalPosition - i + 2, 10) * (uint8_t)(strSalary[i] - 48);
      //Serial.println(longPow(decimalPosition - i + 2, 10) * (uint8_t)(strSalary[i] - 48));
    }
  }
  uint8_t index;
  if(searchEmployees(id, &index))
  {
    employees.internalArray[index].salary = salary;
    syncROM(index);
  }else{
    Serial.println(F("ERROR: This ID doesn't exist"));
  }
  //Serial.println(salary);
}

long longPow(uint8_t power, uint8_t base)
{
  long toReturn = 1;
  for(uint8_t i = 0; i < power; i++)
  {
    toReturn = toReturn * base;
  }
  return toReturn;
}

void titleChange(String command){
  char title[17];
  long id;

  for(uint8_t i = 12; i < 12 + 17; i++)
  {
    if((((uint8_t)command[i] > 47 && (uint8_t)command[i] < 58 )|| command[i] == '.' || command[i] == ' ' || command[i] == '_' || ((uint8_t)command[i] > 64 && (uint8_t)command[i] < 91) || ((uint8_t)command[i] > 60 && (uint8_t)command[i] < 123)) && i < command.length())
    {
      title[i - 12] = command[i];
    }else if(i >= command.length()){
      title[i - 12] = 0;
    }else{
      Serial.println(F("ERROR: The title must be made of recognised characters"));
      //Serial.println(command[i]);
      return;
    }
  }

  id = extractID(command);
  if(id == -1)
  {
    return;
  }

  uint8_t i;
  if(searchEmployees(id, &i))
  {
    for(int j = 0; j < 17; j++)
    {
      employees.internalArray[i].title[j] = title[j];
    }
    syncROM(i);
  }else{
    Serial.println(F("ERROR: This ID doesn't exist"));
  }
}

void deleteAccount(String command){
  long id;

  id = extractID(command);
  uint8_t index = 0;
  if(searchEmployees(id, &index))
  {
    //free(employees.internalArray[index]);
    for(uint8_t i = index + 1; i < employees.count; i++)
    {
      employees.internalArray[i - 1] = employees.internalArray[i];
    }
    employees.count--;
    if(position[1] > 0)
    {
      position[1]--;
    }
    syncROM(-1);
  }else{
    Serial.println(F("ERROR: This ID doesn't exist"));
  }
}

bool searchEmployees(long id, uint8_t *modify)
{
  for(uint8_t i = 0; i < employees.count;i++)
  {
    if(employees.internalArray[i].id== id)
    {
      *modify = i;
      return true;
    }
  }
  return false;
}

inline void assignArray(char* chars1, char* chars2, uint8_t l){
  for(uint8_t i = 0; i < l; i++)
  {
    chars1[i] = chars2[i];
  }
}

void clearSerial(){
  while(Serial.available() > 0)
  {
    Serial.read();
  }
}

inline long extractID(String command)
{
  long id = 0;
  //char charID[]
  for(uint8_t i = 0; i < 7; i++)
  {
    if((int)command[i + 4] < 48 || (int)command[i + 4] > 57)
    {
      Serial.println(F("ERROR: Something wrong with your ID"));
      return -1;
      break;
    }else{
      //charID[i] = command[i + 4];
      id += longPow(6 - i, 10) * ((int)command[i + 4] - 48);
      //Serial.println(longPow10(6 - i) * ((int)command[i + 4] - 48));
    }
  }
  return id;
  
}
