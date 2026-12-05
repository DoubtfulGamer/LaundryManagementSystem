#include <iostream>
#include <fstream>
#include <vector>
#include <filesystem>
#include <ctime>

using namespace std;
//namespace fs = std::filesystem;

#define MAX_CLOTH 10
#define COST_CLOTH 8
#define COST_BEDSHEET 12
#define FREE_BEDSHEETS (10 - clothCount)/2

namespace LaundryApp {
	namespace Config {
		int MAX_CLOTH = 10;
		int COST_CLOTH = 8;
		int COST_BEDSHEET = 12;
	}

	// -- Namespace: LaundryApp::Utils ----------------------------------------------
	namespace Utils {

		string dateFormatted() {
			char buf[12];
			time_t t = time(nullptr);
			strftime(buf, sizeof(buf), "%d%b%Y", localtime(&t));
			return string(buf);
		}

		void waitForKey() {
			cout << "\nPress Enter to continue...";
			cin.ignore(numeric_limits<streamsize>::max(), '\n'); //This deleted anything in the buffer, so 
			cin.get();
		}

		// (10) Generic Programming: search any vector<T*> by numeric ID.
		template <typename T>
		T *findById(vector<T *> &items, int id, int (*getID)(T *)) {
			for (T *item : items)
				if (getID(item) == id)
					return item;
			return nullptr;
		}

		// (10) Generic Programming: print every item in any vector<T*>.
		template <typename T>
		void printList(vector<T *> &items) {
			for (T *item : items)
				cout << "  " << *item << "\n";
		}

		// -- Silent password input -----------------------------------------
		// Turns off console echo using Windows API so nothing is printed
		// while the user types — not even '*'. Plain cin >> then reads the
		// password normally. Echo is always restored before returning.
		string readMaskedPassword() {
			HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
			DWORD mode = 0;
			GetConsoleMode(hStdin, &mode);
			SetConsoleMode(hStdin, mode & ~ENABLE_ECHO_INPUT); // turn echo off

			string pw;
			cin >> pw;

			SetConsoleMode(hStdin, mode); // restore echo
			cout << "\n";
			return pw;
		}

		// -- Custom Caesar cipher ------------------------------------------
		// For a password of length L, character at index i is shifted by
		// (L + 1 + i). Encrypt and decrypt use the same shift, just in
		// opposite directions, so decryptCaesar(encryptCaesar(pw)) == pw.
		string encryptCaesar(string pw) {
			int len = pw.length();
			string result = pw;
			for (int i = 0; i < len; i++) {
				int shift = len + 1 + i;
				result[i] = static_cast<char>(pw[i] + shift);
			}
			return result;
		}

		string decryptCaesar(string pw) {
			int len = pw.length();
			string result = pw;
			for (int i = 0; i < len; i++) {
				int shift = len + 1 + i;
				result[i] = static_cast<char>(pw[i] - shift);
			}
			return result;
		}

	} // namespace Utils
} // namespace LaundryApp

class ParentClass {
	public:
		virtual void login() {}
		virtual void connectExcel() {}
		virtual string getDate() {
			return "";
		}
		virtual void saveToExcel() {}
		virtual void input() {}
		virtual int costCalculate() {
			return 0;
		}
		virtual void getDetails() {}
		virtual int verify() {
			return 0;
		}
		virtual void returnItems() {}
		virtual int sendAnnouncement(char announcementID, int round) {
			return 0;
		}
		virtual ~ParentClass() {}
};

class NonMember : public ParentClass {
	protected:
		int regNo;
		int clothCount;
		int bedsheetCount;

	public:
		void input () {
			cout << "Enter the Registration No. (first 2 and last 4 digits only): ";
			cin >> regNo;

			cout << "Welcome!" << " How many clothes do you want to give?" << endl;
			cin >> clothCount;

			cout << "How many bedsheets do you want to give? (12/- per bedsheet)" << endl;
			cin >> bedsheetCount;
		}
};

class Member : public ParentClass {
	protected:
		string excelFile;
		string currentDate;

	public:
		void login () {
			int pw;

			cout << "Please enter the numeric password: ";
			cin >> pw;
		}

		void connectExcel() {

			string filename = "laundry.csv";
			ifstream checkFile(filename);

			bool isNew = checkFile.peek() == ifstream::traits_type::eof();
			checkFile.close();

			ofstream file(filename, ios::app);

			if (file.is_open()) {
				if (isNew) {
					file << "RegNo,Name\n";
				}
			}

		}

		string getDate() {
			return " ";
		}

		void saveToExcel() {

		}
};

class CollectionService : public Member, public NonMember {
	public:
		int costCalculate() {
			int fine = 0;

			if (clothCount > MAX_CLOTH) {
				fine += clothCount * COST_CLOTH; //Calculating fine for exta clothes (if any)
			}

			if (bedsheetCount > FREE_BEDSHEETS) {
				fine += (bedsheetCount - FREE_BEDSHEETS) * COST_BEDSHEET; //Calculating fine for EXTRA bedsheets (if any)
			}

			//fine += ((bedsheetCount > FREE_BEDSHEETS) ? (bedsheetCount - FREE_BEDSHEETS) * COST_BEDSHEET : 0) + (clothCount > MAX_CLOTH) ? clothCount * COST_CLOTH : 0;
			//ALTERNATE WAY TO ADD BOTH FINES!!!!!!!!!!!!!

			return fine;
		}
};

class DistributionService : public Member {
	protected:
		int regNo;
		bool markLate;

	public:
		void getDetails() {
			cout << "Identify yourself with your registration no.: ";
			cin >> regNo;

			//More code for retrieving data from the CSV file
		}

		int verify () {
			cout << "Are the above mentioned details correct? (1 = True, 0 = False)" << endl;
			cin >> markLate;

			return 1;
		}

		void returnItems () {

		}
};

class MaintenanceService : public Member {
	protected:
		char announcementID;
		int round;

	public:
		MaintenanceService () {
			cout << "c - Collection & d - Distribution: ";
			cin >> announcementID;
			cout << "1st or 2nd? ";
			cin >> round;
		}

		int sendAnnouncement(char announcementID, int round) {
			switch (announcementID) {
				case 'c':
					switch (round) {
						case 1:
							return 1;
						case 2:
							return 2;
						default:
							throw invalid_argument("Invalid round for collection");
					}

				case 'd':
					switch (round) {
						case 1:
							return 3;
						case 2:
							return 4;
						default:
							throw invalid_argument("Invalid round for distribution");
					}

				default:
					throw invalid_argument("Invalid announcement ID");
			}
		}
};

int main () {
	int selection = 0;

	do {
		cout << "\n"
		     << "+------------------------------------------------+\n"
		     << "|        HOSTEL LAUNDRY MANAGEMENT SYSTEM        |\n"
		     << "|------------------------------------------------|\n"
		     << "|   1.  Send Maintenance Announcement            |\n"
		     << "|   2.  Collection                               |\n"
		     << "|   3.  Distribution                             |\n"
		     << "|   4.  Add Student                              |\n"
		     << "|   5.  Remove Student                           |\n"
		     << "|   6.  Display All Fines                        |\n"
		     << "|   7.  Filter Records by Status                 |\n"
		     << "|   8.  View All Students                        |\n"
		     << "|   9.  Verify Records                           |\n"
		     << "|  10.  Change Password                          |\n"
		     << "|  11.  Bulk Add Students from CSV               |\n"
		     << "|   0.  Exit                                     |\n"
		     << "+------------------------------------------------+\n"
		     << "Enter choice: ";

		cin >> selection;
		ParentClass* obj = nullptr; //Uses runtime polymporphism to decide which object to create depending on user input!

		switch (selection) { //The DECIDER for which object to create
			case 1:
				obj = new MaintenanceService();

				char type;
				int round;
				cout << "c/d: ";
				cin >> type;
				cout << "round: ";
				cin >> round;

				try {
					cout << "Code: " << obj -> sendAnnouncement(type, round) << endl;
				} catch (exception& e) {
					cout << e.what() << endl;
				}
				waitForKey();
				break;
				//case 2:
		}
	} while (selection != 0);
}