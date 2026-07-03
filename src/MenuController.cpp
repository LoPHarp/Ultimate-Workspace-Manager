#include "MenuController.hpp"

#include <iostream>
#include <string>

using namespace std;

int StrInInt(const string& inStr)
{
	if (inStr.size() == 0) return 0;
	
	int res = 0;
	for (char symb : inStr)
	{
		if (symb >= '0' && symb <= '9')
			res = res * 10 + (symb - '0');
		else
			return 0;
	}
	return res;
}

void startMenuController()
{
	while (true)
	{
		cout << "1 - Change audio" << endl;
		string choise = "";
		cin >> choise;
		int a = StrInInt(choise);
		switch (a)
		{
		case 1:
		{
			return;
		}

		default:
			break;
		}
	}
}