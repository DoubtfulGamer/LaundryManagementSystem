#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <windows.h>
#include "laundrynamespace.h"

using namespace std;

bool g_authenticated = false;

string PW_FILE = "password.txt";

void doLogin()
{
	string storedPw;

	ifstream fin(PW_FILE);
	if (!fin.is_open())
	{
		// First-time setup: password file doesn't exist yet, so prompt user to create one
		cout << "\nNo password file found. Please set a password.\n";
		cout << "New password (nothing will be shown while typing): ";
		string pw = LaundryApp::Utilities::readMaskedPassword();

		ofstream fout(PW_FILE);
		if (!fout.is_open())
			throw runtime_error("Cannot create " + PW_FILE + ".");

		// Encrypt before storing so the password isn't saved as plain text
		fout << LaundryApp::Utilities::encryptCaesar(pw) << "\n";

		fout.close();

		cout << "Password saved to " << PW_FILE << ". Please restart and log in.\n";
		exit(0);
	}

	getline(fin, storedPw);
	// Strip trailing newline/carriage-return characters that may appear on Windows (\r\n line endings)
	while (!storedPw.empty() &&
		   (storedPw.back() == '\n' || storedPw.back() == '\r'))
		storedPw.pop_back();
	storedPw = LaundryApp::Utilities::decryptCaesar(storedPw); // Decrypt to compare against user input

	cout << "\n\\______LOGIN______/\n";
	// Give the user 3 attempts before locking them out
	for (int tries = 3; tries > 0; tries--)
	{
		cout << "Password (" << tries << " attempt(s) left, nothing will be shown): ";
		string pw = LaundryApp::Utilities::readMaskedPassword();
		if (pw == storedPw)
		{
			g_authenticated = true; // Set the global flag so later service calls know login succeeded
			cout << "Access granted!\n";
			return;
		}
		cout << "Wrong password.\n";
	}
	throw runtime_error("Too many failed attempts. Exiting...");
}

void changePassword()
{
	ifstream fin(PW_FILE);
	if (!fin.is_open())
		throw runtime_error("Cannot open " + PW_FILE + ".");

	string storedPw;
	getline(fin, storedPw);

	// Strip trailing whitespace/carriage returns before decrypting
	while (!storedPw.empty() &&
		   (storedPw.back() == '\n' || storedPw.back() == '\r'))
		storedPw.pop_back();
	storedPw = LaundryApp::Utilities::decryptCaesar(storedPw);

	fin.close();

	// Require the current password before allowing a change (re-authentication)
	cout << "Current password (nothing will be shown): ";
	string cur = LaundryApp::Utilities::readMaskedPassword();
	if (cur != storedPw)
		throw runtime_error("Incorrect current password.");

	cout << "New password (nothing will be shown): ";
	string newPw = LaundryApp::Utilities::readMaskedPassword();
	if (newPw.empty())
		throw runtime_error("Password cannot be empty.");

	ofstream fout(PW_FILE);
	if (!fout.is_open())
		throw runtime_error("Cannot write to " + PW_FILE + ".");

	fout << LaundryApp::Utilities::encryptCaesar(newPw) << "\n"; // Encrypt before saving

	fout.close();

	cout << "Password changed successfully.\n";
}

struct FineRecord
{
	int reg_no;
	string studentName;
	int amount;

	FineRecord(int r, const string &n, int a) : reg_no(r), studentName(n), amount(a) {}
};

class Student
{
	int reg_no;
	string name;

public:
	Student() : reg_no(0), name("Unknown") {}
	Student(int r, const string &n) : reg_no(r), name(n) {}

	int getRegNo() const
	{
		return reg_no;
	}
	string getName() const
	{
		return name;
	}

	// Compares students by reg_no only — used when searching/deduplicating
	bool operator==(const Student &other) const
	{
		return reg_no == other.reg_no;
	}

	// Allows printing a Student directly to an output stream (e.g. cout << student)
	friend ostream &operator<<(ostream &os, const Student &s)
	{
		os << "[" << s.reg_no << "]  " << s.name;
		return os;
	}

	friend class MemberDB; // MemberDB can access private reg_no and name directly for CSV saving
};

class LaundryRecord
{
	Student *student;
	int fine;
	int cloth_count;
	int bedsheet_count;
	string date;
	string status;

public:
	LaundryRecord(Student *s, int c, int b, const string &d, int f)
		: student(s), fine(f), cloth_count(c), bedsheet_count(b), date(d), status("Pending") {}

	Student *getStudent() const
	{
		return student;
	}
	int getFine() const
	{
		return fine;
	}
	int getcloth_count() const
	{
		return cloth_count;
	}
	int getbedsheet_count() const
	{
		return bedsheet_count;
	}
	string getDate() const
	{
		return date;
	}
	string getStatus() const
	{
		return status;
	}

	void setStatus(const string &s)
	{
		status = s;
	}
	void setStudent(Student *s)
	{
		student = s;
	}

	friend void displayRecord(const LaundryRecord &r); // Allows the free function below to access private fields

	// Stream operator for compact single-line record display (used in listing all records)
	friend ostream &operator<<(ostream &os, const LaundryRecord &r)
	{
		os << *r.student;
		os << "  Clothes: " << r.cloth_count
		   << "  Bedsheets: " << r.bedsheet_count
		   << "  Date: " << r.date
		   << "  Status: " << r.status;
		if (r.fine > 0)
			os << "  Fine: Rs." << r.fine;
		else
			os << "  No Fine";
		return os;
	}
};

// Verbose multi-line display of a single record — used during collection/verification
void displayRecord(const LaundryRecord &r)
{
	string sName = r.student->getName();
	int sReg = r.student->getRegNo();
	cout << "\n\\___LAUNDRY RECORD___/\n"
		 << "Student: " << sName << "\n"
		 << "reg_no: " << sReg << "\n"
		 << "Clothes: " << r.cloth_count << "\n"
		 << "Bedsheets: " << r.bedsheet_count << "\n"
		 << "Date: " << r.date << "\n"
		 << "Status: " << r.status << "\n";
	if (r.fine > 0)
		cout << "Fine: Rs." << r.fine << "\n";
	else
		cout << "Fine: None\n";
	cout << "----------------------\n";
}

// Abstract base class for all CSV-backed databases.
// Centralises file open logic and enforces load/save/display on all subclasses.
class BaseDB
{
protected:
	string filename;

	bool openForRead(ifstream &file)
	{
		file.open(filename);
		return file.is_open();
	}

	void openForWrite(ofstream &file)
	{
		file.open(filename);
		if (!file.is_open())
			throw runtime_error("Cannot write to " + filename);
	}

	// Removes trailing '\r' that appears on Windows when reading Unix-style CSVs
	void trimLine(string &line)
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
	}

public:
	explicit BaseDB(const string &f) : filename(f) {}

	// Pure virtual interface — every DB must implement these three operations
	virtual void load() = 0;
	virtual void save() = 0;
	virtual void displayAll() const = 0;

	virtual ~BaseDB() {}
};

class FinesDB : public BaseDB
{
	vector<FineRecord> fines;

public:
	explicit FinesDB(const string &f) : BaseDB(f)
	{
		load();
	}

	void load() override
	{
		ifstream file;
		if (!openForRead(file))
			return;

		string line;
		getline(file, line); // Skip the CSV header row
		while (getline(file, line))
		{
			if (line.empty())
				continue;

			stringstream ss(line);
			string temp, name;
			int reg_no, fine;

			try
			{
				getline(ss, temp, ',');
				reg_no = stoi(temp);
				getline(ss, name, ',');
				getline(ss, temp, ',');
				fine = stoi(temp);
				trimLine(name); // Clean up name field in case of Windows line endings
				fines.push_back(FineRecord(reg_no, name, fine));
			}
			catch (...)
			{
				// Silently skip malformed rows rather than crashing on corrupt data
			}
		}
	}

	void save() override
	{
		ofstream file;
		openForWrite(file);
		file << "reg_no,Name,Fine\n";

		for (const struct FineRecord &f : fines)
			file << f.reg_no << "," << f.studentName << "," << f.amount << "\n";
	}

	void displayAll() const override
	{
		cout << "\n\\___ALL OUTSTANDING FINES___/\n";

		if (fines.empty())
		{
			cout << "No outstanding fines.\n";
		}
		else
		{
			for (const struct FineRecord &f : fines)
				cout << "[" << f.reg_no << "] " << f.studentName << " - Rs." << f.amount << "\n";
		}
		cout << "-----------------------------\n";
	}

	// Adds to an existing fine if the student already has one; otherwise creates a new record
	void addFine(int reg_no, const string &name, int amount)
	{
		if (amount <= 0)
			return;

		for (struct FineRecord &f : fines)
		{
			if (f.reg_no == reg_no)
			{
				f.amount += amount; // Accumulate onto existing balance
				save();
				return;
			}
		}

		fines.push_back(FineRecord(reg_no, name, amount));
		save();
	}

	int getFine(int reg_no) const
	{
		for (const struct FineRecord &f : fines)
		{
			if (f.reg_no == reg_no)
				return f.amount;
		}
		return 0;
	}

	void clearFine(int reg_no)
	{
		for (int i = 0; i < (int)fines.size(); i++)
		{
			if (fines[i].reg_no == reg_no)
			{
				fines.erase(fines.begin() + i); // Remove by index since iterators would need special handling after erase
				break;
			}
		}
		save();
	}
};

class MemberDB : public BaseDB
{
	vector<Student *> students; // Heap-allocated so records survive function returns and can be referenced by LaundryRecords

public:
	explicit MemberDB(const string &f) : BaseDB(f)
	{
		load();
	}

	// Destructor walks the pointer vector and frees every heap-allocated Student
	~MemberDB()
	{
		for (Student *s : students)
			delete s;
	}

	// Copying is disabled — two MemberDB objects sharing the same raw pointers would cause double-free on destruction

	void load() override
	{
		ifstream file;
		if (!openForRead(file))
			return;

		string line;
		getline(file, line); // Skip CSV header
		while (getline(file, line))
		{
			if (line.empty())
				continue;
			stringstream ss(line);
			string temp, n;
			int r;
			getline(ss, temp, ',');
			r = stoi(temp);
			getline(ss, n, ',');
			if (!n.empty() && n.back() == '\r')
				n.pop_back(); // Windows line-ending fix
			students.push_back(new Student(r, n));
		}
	}

	void save() override
	{
		ofstream file;
		openForWrite(file);
		file << "reg_no,Name\n";
		// Access private members directly via the friend declaration in Student
		for (Student *s : students)
			file << s->reg_no << "," << s->name << "\n";
	}

	void displayAll() const override
	{
		if (students.empty())
		{
			cout << "No students on record.\n";
			return;
		}
		cout << "\n\\___STUDENT REGISTER___/\n";
		for (Student *s : students)
			cout << "  " << *s << "\n";
		cout << "------------------------\n";
	}

	void addStudent(int reg_no, const string &name)
	{
		// Reuse the generic findById helper from the namespace to prevent duplicate reg_nos
		if (LaundryApp::Utilities::findById<Student>(students, reg_no))
			throw runtime_error("Student with reg_no " + to_string(reg_no) + " already exists!");
		students.push_back(new Student(reg_no, name));
		save();
		cout << "Student added successfully.\n";
	}

	void removeStudent(int reg_no)
	{
		int idx = -1;
		for (int i = 0; i < (int)students.size(); i++)
		{
			if (students[i] -> reg_no == reg_no)
			{
				idx = i;
				break;
			}
		}
		if (idx == -1)
			throw runtime_error("No student found with reg_no " + to_string(reg_no));
		cout << "Removed: " << *students[idx] << "\n";
		delete students[idx]; // Free heap memory before erasing the pointer from the vector
		students.erase(students.begin() + idx);
		save();
	}

	Student *find(int reg_no)
	{
		return LaundryApp::Utilities::findById<Student>(students, reg_no);
	}
};

class RecordDB : public BaseDB
{
	MemberDB *memberDB; // Used to resolve reg_no → Student* when loading records from CSV
	vector<LaundryRecord *> records;

public:
	RecordDB(const string &f, MemberDB *mdb) : BaseDB(f), memberDB(mdb)
	{
		load();
	}

	~RecordDB()
	{
		for (class LaundryRecord *r : records)
			delete r;
	}

	void load() override
	{
		ifstream file;
		if (!openForRead(file))
			return;

		string line;
		getline(file, line); // Skip CSV header
		while (getline(file, line))
		{
			if (line.empty())
				continue;
			stringstream ss(line);
			string temp, dt, st;
			int r, c, b, fa;
			try
			{
				getline(ss, temp, ',');
				r = stoi(temp);
				getline(ss, temp, ',');
				c = stoi(temp);
				getline(ss, temp, ',');
				b = stoi(temp);
				getline(ss, temp, ',');
				fa = stoi(temp);
				getline(ss, dt, ',');
				getline(ss, st, ',');
				trimLine(st);
				// Look up the live Student object so the record holds a valid pointer, not a dangling one
				Student *s = memberDB->find(r);
				LaundryRecord *rec = new LaundryRecord(s, c, b, dt, fa);
				rec->setStatus(st);
				records.push_back(rec);
			}
			catch (...)
			{
				// Skip rows with missing/corrupt fields
			}
		}
	}

	void save() override
	{
		ofstream file;
		openForWrite(file);
		file << "reg_no,cloth_count,bedsheet_count,FineAmount,Date,Status\n";
		for (LaundryRecord *r : records)
		{
			// Guard against null student pointer (e.g. student was removed after the record was created)
			int reg_no = r->getStudent() ? r->getStudent()->getRegNo() : 0;
			file << reg_no << ","
				 << r->getcloth_count() << ","
				 << r->getbedsheet_count() << ","
				 << r->getFine() << ","
				 << r->getDate() << ","
				 << r->getStatus() << "\n";
		}
	}

	void displayAll() const override
	{
		if (records.empty())
		{
			cout << "No records on file.\n";
			return;
		}
		cout << "\n\\___ALL RECORDS___/\n";
		for (LaundryRecord *r : records)
			cout << *r << "\n";
		cout << "-------------------\n";
	}

	void add(LaundryRecord *r)
	{
		records.push_back(r);
		save(); // Persist immediately so data isn't lost if the program crashes
	}

	// Totals up all pending clothes/bedsheets for a student across multiple submissions
	void getPendingItems(int reg_no, int &totalClothes, int &totalBedsheets) const
	{
		totalClothes = 0;
		totalBedsheets = 0;
		for (LaundryRecord *r : records)
		{
			if (r->getStudent() && r->getStudent()->getRegNo() == reg_no && r->getStatus() == "Pending")
			{
				totalClothes += r->getcloth_count();
				totalBedsheets += r->getbedsheet_count();
			}
		}
	}

	void filterByStatus(const string &statusFilter) const
	{
		cout << "\n\\___Records (Status: " << statusFilter << ")___/\n";
		bool not_empty = false;
		for (LaundryRecord *r : records)
		{
			if (r->getStatus() == statusFilter)
			{
				cout << *r << "\n";
				not_empty = true;
			}
		}
		if (!not_empty)
			cout << "No records found with status \"" << statusFilter << "\".\n";
	}

	// Walks through every pending record interactively, letting the operator confirm distribution one by one
	void verifyRecords()
	{
		cout << "\n\\___Pending Records___/\n";
		bool not_empty = false;
		for (LaundryRecord *r : records)
		{
			if (r->getStatus() == "Pending")
			{
				displayRecord(*r);
				char ans;
				cout << "Mark as Distributed? (y/n): ";
				cin >> ans;
				if (ans == 'y' || ans == 'Y')
				{
					r->setStatus("Distributed");
					cout << "Marked as Distributed.\n";
				}
				not_empty = true;
			}
		}
		if (!not_empty)
			cout << "No pending records to verify.\n";
		save();
	}

	// Marks all pending records for a given student as Distributed in one go
	void markDistributed(int reg_no)
	{
		bool found = false;
		for (LaundryRecord *r : records)
		{
			if (r->getStudent() && r->getStudent()->getRegNo() == reg_no && r->getStatus() == "Pending")
			{
				r->setStatus("Distributed");
				found = true;
			}
		}
		if (found)
		{
			save();
			cout << "Records updated to Distributed.\n";
		}
		else
			cout << "No pending records found for this student.\n";
	}
};

// Abstract base providing a uniform interface for all service types.
// Virtual methods with default no-op implementations so subclasses only override what they need.
class ParentClass
{
public:
	virtual void login() {}
	virtual void connectDB(MemberDB *, RecordDB *, FinesDB *) {}
	virtual string getDate()
	{
		return LaundryApp::Utilities::dateFormatted();
	}
	virtual void saveToFile() {}
	virtual void input() {}
	virtual int costCalculate()
	{
		return 0;
	}
	virtual void getDetails() {}
	virtual bool verify()
	{
		return false;
	}
	virtual void returnItems() {}
	virtual int sendAnnouncement()
	{
		return 0;
	}
	virtual void run() {}
	virtual ~ParentClass() {}
};

// NonMember holds input logic for students who may not be in the DB (walk-ins).
// Uses virtual inheritance so CollectionService (which inherits both Member and NonMember)
// only gets one copy of ParentClass.
class NonMember : virtual public ParentClass
{
protected:
	int reg_no, cloth_count, bedsheet_count;

public:
	NonMember() : reg_no(0), cloth_count(0), bedsheet_count(0) {}

	void input() override
	{
		cout << "  Clothes  (first " << LaundryApp::Config::max_clothes_free << " free, Rs." << LaundryApp::Config::cost_per_cloth << " per extra): ";
		cin >> cloth_count;
		// Available free bedsheets scale inversely with clothes: fewer clothes = more free bedsheet slots
		int freeSheets = max(0, (10 - cloth_count) / 2);
		cout << "  Bedsheets (first " << freeSheets
			 << " free, Rs." << LaundryApp::Config::cost_per_bedsheet << " per extra): ";
		cin >> bedsheet_count;
	}
};

// Member handles authentication and DB wiring shared by all staff-facing services
class Member : virtual public ParentClass
{
protected:
	MemberDB *db;
	RecordDB *recDB;
	FinesDB *finesDB;
	string currentDate;
	bool loggedIn;

public:
	Member() : db(nullptr), recDB(nullptr), finesDB(nullptr), currentDate(LaundryApp::Utilities::dateFormatted()), loggedIn(false) {}

	virtual ~Member() {}

	// Guards every service: operation is refused if the global login flag was never set
	void login() override
	{
		if (!g_authenticated)
			throw runtime_error("Not authenticated. Please log in first.");
		loggedIn = true;
	}

	void connectDB(MemberDB *d, RecordDB *r, FinesDB *f) override
	{
		db = d;
		recDB = r;
		finesDB = f;
	}

	string getDate() override
	{
		return currentDate;
	}
};

// CollectionService uses multiple inheritance (Member + NonMember).
// Virtual inheritance on both parents ensures only one ParentClass subobject exists.
class CollectionService : public Member, public NonMember
{
	static int total_collections; // Shared across all instances to count the session's total submissions

public:
	// Disambiguates input() — without this, the compiler can't choose between Member's and NonMember's versions
	void input() override
	{
		NonMember::input();
	}

	int costCalculate() override
	{
		return costCalculate(cloth_count, bedsheet_count);
	}

	// Fine logic: clothes beyond the free allowance are charged per item;
	// free bedsheet slots decrease as clothes increase (inverse relationship)
	int costCalculate(int c, int b)
	{
		int max_clothes_free = LaundryApp::Config::max_clothes_free;
		int cost_per_cloth = LaundryApp::Config::cost_per_cloth;
		int cost_per_bedsheet = LaundryApp::Config::cost_per_bedsheet;

		int cloth_fine = 0, bedsheet_fine = 0;

		if (c > max_clothes_free)
			cloth_fine = (c - max_clothes_free) * cost_per_cloth;

		// Free bedsheets = half the remaining clothes slots (capped at 0)
		int free_bedsheets = max(0, (10 - c) / 2);
		if (b > free_bedsheets)
			bedsheet_fine = (b - free_bedsheets) * cost_per_bedsheet;

		return cloth_fine + bedsheet_fine;
	}

	static int getTotalCollections()
	{
		return total_collections;
	}

	void run() override
	{
		login();
		if (!loggedIn)
			return;
		if (!db || !recDB || !finesDB)
			throw runtime_error("Database not connected!");

		cout << "\n\\______COLLECTION SERVICE (enter 0 to stop)______/\n";
		while (1)
		{
			cout << "\nEnter reg_no (0 to EXIT): ";
			cin >> reg_no;
			if (reg_no == 0)
			{
				cout << "Collection ended.\n";
				break;
			}

			try
			{
				Student *s = db->find(reg_no);
				if (!s)
					throw runtime_error("Student not found. Add them first (Option 4).");

				int existingFine = finesDB->getFine(reg_no);
				if (existingFine > 0)
					cout << "  WARNING: Existing fine due: Rs." << existingFine << "\n";

				input();

				int fineAmt = costCalculate();
				LaundryRecord *rec = new LaundryRecord(s, cloth_count, bedsheet_count, Member::getDate(), fineAmt);
				recDB->add(rec);
				displayRecord(*rec);

				if (fineAmt > 0)
				{
					cout << "  New Fine: Rs." << fineAmt << "\n";
					finesDB->addFine(reg_no, s->getName(), fineAmt);
					cout << "  Total Fine Due: Rs." << finesDB->getFine(reg_no) << "\n";
				}
				else
				{
					cout << "  No fine for this submission.\n";
				}

				total_collections++;
			}
			catch (runtime_error &e)
			{
				cerr << "  ERROR: UNKOWN ERROR " << e.what() << "\n";
			}
		}
	}
};

int CollectionService::total_collections = 0;

class DistributionService : public Member
{
	int reg_no;
	Student *found;

public:
	DistributionService() : reg_no(0), found(nullptr) {}

	void getDetails() override
	{
		if (!db)
			throw runtime_error("Database not connected!");
		found = db->find(reg_no);
		if (!found)
			throw runtime_error("Student reg_no " + to_string(reg_no) + " not found!");

		int totalClothes = 0, totalBedsheets = 0;
		recDB->getPendingItems(reg_no, totalClothes, totalBedsheets);
		int existingFine = finesDB->getFine(reg_no);

		cout << "\n\\___STUDENT DISTRIBUTION DETAILS___/\n"
			 << "Name: " << found->getName() << "\n"
			 << "reg_no: " << found->getRegNo() << "\n"
			 << "Clothes: " << totalClothes << " (pending)\n"
			 << "Bedsheets: " << totalBedsheets << " (pending)\n";

		if (existingFine > 0)
			cout << "FINE DUE: Rs." << existingFine << " (must be paid)\n";
		else
			cout << "No fines due.\n";
		cout << "------------------------------------\n";

		if (totalClothes == 0 && totalBedsheets == 0)
			cout << "No pending laundry for this student.\n";
	}

	bool verify() override
	{
		char ans;
		cout << "Confirm details correct? (y/n): ";
		cin >> ans;
		return (ans == 'y' || ans == 'Y');
	}

	void returnItems() override
	{
		if (!found || !recDB)
			return;
		int existingFine = finesDB->getFine(reg_no);
		if (existingFine > 0)
		{
			cout << "Outstanding fine: Rs." << existingFine << "\n";
			char payChoice;
			cout << "Has the student paid the fine? (y/n): ";
			cin >> payChoice;
			if (payChoice == 'y' || payChoice == 'Y')
			{
				finesDB->clearFine(reg_no);
				cout << "Fine cleared.\n";
			}
			else
			{
				// Fine stays on record, but items are still returned to avoid holding laundry hostage
				cout << "Fine still pending. Items will still be distributed.\n";
			}
		}
		cout << "Returning items to " << found->getName() << "...\n";
		recDB->markDistributed(reg_no);
	}

	void run() override
	{
		login();
		if (!loggedIn)
			return;
		if (!db || !recDB || !finesDB)
			throw runtime_error("Database not connected!");

		cout << "\n\\______DISTRIBUTION SERVICE (enter 0 to stop)______/\n";
		while (true)
		{
			cout << "\nEnter reg_no (0 to EXIT): ";
			cin >> reg_no;
			if (reg_no == 0)
			{
				cout << "Distribution ended.\n";
				break;
			}
			try
			{
				getDetails();
				if (!verify())
				{
					cout << "Skipped.\n";
					continue;
				}
				returnItems();
			}
			catch (runtime_error &e)
			{
				cerr << "  ERROR: UNKOWN ERROR " << e.what() << "\n";
			}
		}
	}
};

class MaintenanceService : public Member
{
	char announcementID;
	int round;

public:
	MaintenanceService() : announcementID('c'), round(1) {}

	int sendAnnouncement() override
	{
		return sendAnnouncement(announcementID, round);
	}

	// Returns an integer code representing which announcement was sent —
	// useful if the caller needs to log or react to the specific announcement type
	int sendAnnouncement(char id, int r)
	{
		if (id == 'c')
		{
			if (r == 1)
			{
				cout << "Om Sri Sairam, this is an announcement from the Hostel Essentials Department. Brothers who want to avail laundry services can give their clothes in Room number B17 for 20 minutes from now. I repeat, brothers who want to avail laundry services can give their clothes in Room number B17 for 20 minutes from now.\n";
				return 1;
			}
			if (r == 2)
			{
				cout << "Om Sri Sairam, this is an announcement from the Hostel Essentials Department. Brothers who want to avail laundry services can give their clothes in Room number B17 for 20 minutes from now. THis will be the last collection of clothes.I repeat, brothers who want to avail laundry services can give their clothes in Room number B17 for 20 minutes from now. THis will be the last collection of clothes.\n";
				return 2;
			}
			throw invalid_argument("Collection round must be 1 or 2.");
		}
		else if (id == 'd')
		{
			if (r == 1)
			{
				cout << "Om Sri Sairam, this is an announcement from the Hostel Essentials Department. Brothers who have given their clothes can take those back from Room number B17 for 20 minutes from now. I repeat, brothers who have given their clothes can take those back from Room number B17 for 20 minutes from now.\n";
				return 3;
			}
			if (r == 2)
			{
				cout << "Om Sri Sairam, this is an announcement from the Hostel Essentials Department. Brothers who have given their clothes can take those back from Room number B17 for 20 minutes from now. This will be the last distribution of clothes. I repeat, brothers who have given their clothes can take those back from Room number B17 for 20 minutes from now. This will be the last distribution of clothes.\n";
				return 4;
			}
			throw invalid_argument("Distribution round must be 1 or 2.");
		}
		throw invalid_argument("Use 'c' (Collection) or 'd' (Distribution).");
	}

	void run() override
	{
		login();
		if (!loggedIn)
			return;
		cout << "\n\\______Maintenance Announcement______/\n"
			 << "Type (c = Collection / d = Distribution): ";
		cin >> announcementID;
		cout << "Round (1 or 2): ";
		cin >> round;
		int code = sendAnnouncement();
		cout << "Announcement sent. Code: " << code << "\n";
	}
};

int main()
{
	try
	{
		doLogin();
	}
	catch (exception &e)
	{
		cerr << "ERROR: FATAL ERROR " << e.what() << "\n";
		return 1;
	}

	MemberDB db("students.csv");
	RecordDB recDB("records.csv", &db); // RecordDB needs MemberDB to resolve student pointers on load
	FinesDB finesDB("fines.csv");

	int i = -1;
	do
	{
		cout << "\n\\______HOSTEL LAUNDRY MANAGEMENT SYSTEM______/\n"
			 << "1.  Send Maintenance Announcement\n"
			 << "2.  Collection\n"
			 << "3.  Distribution\n"
			 << "4.  Add Student\n"
			 << "5.  Remove Student\n"
			 << "6.  Display All Fines\n"
			 << "7.  Filter Records by Status\n"
			 << "8.  View All Students\n"
			 << "9.  Verify Records\n"
			 << "10. Change Password\n"
			 << "0.  EXIT\n"
			 << "Enter choice: ";
		cin >> i;

		// Polymorphism in action: each case creates the right subclass but stores it as a ParentClass pointer,
		// so run() dispatches to the correct override at runtime via the vtable
		ParentClass *obj = nullptr;

		try
		{
			switch (i)
			{
			case 1:
				obj = new MaintenanceService();
				obj->connectDB(&db, &recDB, &finesDB);
				obj->run();
				LaundryApp::Utilities::waitForKey();
				break;

			case 2:
				obj = new CollectionService();
				obj->connectDB(&db, &recDB, &finesDB);
				obj->run();
				cout << "STUDENTS SERVED IN THIS SESSION: "
					 << CollectionService::getTotalCollections() << "\n";
				LaundryApp::Utilities::waitForKey();
				break;

			case 3:
				obj = new DistributionService();
				obj->connectDB(&db, &recDB, &finesDB);
				obj->run();
				LaundryApp::Utilities::waitForKey();
				break;

			case 4:
			{
				int r;
				string n;
				cout << "reg_no: ";
				cin >> r;
				cout << "Name: ";
				cin >> n;
				db.addStudent(r, n);
				LaundryApp::Utilities::waitForKey();
				break;
			}

			case 5:
			{
				int r;
				cout << "reg_no to remove: ";
				cin >> r;
				db.removeStudent(r);
				LaundryApp::Utilities::waitForKey();
				break;
			}

			case 6:
				finesDB.displayAll();
				LaundryApp::Utilities::waitForKey();
				break;

			case 7:
			{
				string st;
				cout << "Enter status (Pending / Distributed): ";
				cin >> st;
				recDB.filterByStatus(st);
				LaundryApp::Utilities::waitForKey();
				break;
			}

			case 8:
				db.displayAll();
				LaundryApp::Utilities::waitForKey();
				break;

			case 9:
				recDB.verifyRecords();
				LaundryApp::Utilities::waitForKey();
				break;

			case 0:
				cout << "\n\\___Session Summary___/\n"
					 << "Total students served: " << CollectionService::getTotalCollections() << "\n"
					 << "Goodbye!\n";
				break;

			case 10:
				changePassword();
				LaundryApp::Utilities::waitForKey();
				break;

			default:
				cout << "Invalid choice. Enter 0-11.\n";
				LaundryApp::Utilities::waitForKey();
			}
		}
		catch (invalid_argument &e)
		{
			cerr << "ERROR: INVALID INPUT " << e.what() << "\n";
			LaundryApp::Utilities::waitForKey();
		}
		catch (runtime_error &e)
		{
			cerr << "ERROR: RUNTIME ERROR " << e.what() << "\n";
			LaundryApp::Utilities::waitForKey();
		}
		catch (exception &e)
		{
			cerr << "ERROR: UNKNOWN ERROR " << e.what() << "\n";
			LaundryApp::Utilities::waitForKey();
		}
		delete obj; // Free the service object created this iteration; safe even if obj is nullptr

	} while (i != 0);

	return 0;
}