#include <iostream>
#include <ctime>
#include <limits>
#include <vector>

using namespace std;

namespace LaundryApp
{
	namespace Config
	{
		int max_clothes_free = 10; // students can submit up to this many clothes without being charged
		int cost_per_cloth = 8;
		int cost_per_bedsheet = 12;
	}

	namespace Utilities
	{

		// builds a compact date string like "07Apr2026" for stamping onto records
		string dateFormatted()
		{
			char ftime[12];
			time_t t = time(nullptr);
			strftime(ftime, sizeof(ftime), "%d%b%Y", localtime(&t));
			return string(ftime);
		}

		// pauses the screen so the user can read output before the menu redraws
		void waitForKey()
		{
			cout << "\nPress Enter to continue...";
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cin.get();
		}

		// walks a list of pointers and returns the one whose reg number matches,
		// or nullptr if nobody in the list has that ID
		template <typename T>
		T *findById(vector<T *> &items, int id)
		{
			for (T *item : items)
				if (item->getRegNo() == id)
					return item;
			return nullptr;
		}

		template <typename T>
		void printList(vector<T *> &items)
		{
			for (T *item : items)
				cout << "  " << *item << "\n";
		}

		// The Windows console normally shows every character you type — that's "echo".
		// We need to turn that off while the password is being typed, then turn it back on.
		//
		// First we save a snapshot of all the current console settings into 'mode'.
		// Then we flip off just the echo flag using a bitmask, leaving everything else
		// (like Ctrl+C handling) exactly as it was. Once the password is read,
		// we hand the original snapshot back to Windows to restore things as they were.
		string readMaskedPassword()
		{
			HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
			DWORD mode = 0;
			GetConsoleMode(hStdin, &mode);
			SetConsoleMode(hStdin, mode & ~ENABLE_ECHO_INPUT);

			string pw;
			cin >> pw;

			SetConsoleMode(hStdin, mode);
			cout << "\n";
			return pw;
		}

		// each character is shifted by a position-dependent amount (length + 1 + index),
		// so the same character encrypts differently depending on where it appears —
		// slightly stronger than a plain Caesar cipher
		string encryptCaesar(const string &pw)
		{
			int len = pw.length();
			string result = pw;
			for (int i = 0; i < len; i++)
			{
				int shift = len + 1 + i;
				result[i] = pw[i] + shift;
			}
			return result;
		}

		// exact mirror of encryption: subtract the same position-dependent shift to get back the original
		string decryptCaesar(const string &pw)
		{
			int len = pw.length();
			string result = pw;
			for (int i = 0; i < len; i++)
			{
				int shift = len + 1 + i;
				result[i] = pw[i] - shift;
			}
			return result;
		}

	}
}