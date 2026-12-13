// ============================================================
//  Hotel Management System
// ============================================================
#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <limits> 
#include <stdexcept>
using namespace std;

#define TAX_RATE 0.16                // 16% tax on every bill

// Fixed values: room limit and the file where data is saved
const int MAX_ROOMS = 50;
const string DATA_FILE = "hotel_data.txt";

// Three types of rooms
enum RoomType { SINGLE = 1, DOUBLE_ROOM = 2, DELUXE = 3 };

// All the information of one room
struct Room
{
    int number;
    RoomType type;
    double pricePerNight;
    bool isBooked;
    int guestKey;          // unique key of the guest (0 means no guest)
    string guestName;
    string guestPhone;
    int nights;
};

// Global data used by all functions
Room rooms[MAX_ROOMS];     // array to store all rooms
int roomCount = 0;         // rooms added so far
int nextGuestKey = 1001;   // key for the next guest

// Price x nights
inline double roomTotal(double price, int nights) {
    return price * nights;
}

// Discount for long stays: 10+ nights = 15%, 5+ nights = 10%
auto discountPercent = [](int nights) {
    if (nights >= 10) return 15;
    if (nights >= 5)  return 10;
    return 0;
    };

// ============================================================
//  Helper functions
// ============================================================

// Keeps asking until the user enters a valid number
int readInt(const string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail() || value < minVal || value > maxVal) {
            // Reset the input and throw away the wrong text
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input! Enter a number between "
                << minVal << " and " << maxVal << ".\n";
        }
        else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
    }
}

// Reads a full line, so names can have spaces
string readText(const string& prompt) {
    string text;
    do {
        cout << prompt;
        getline(cin, text);
    } while (text.empty());
    return text;
}

// Turns the room type into a word for display
string typeToString(RoomType t) {
    switch (t) {
    case SINGLE:      return "Single";
    case DOUBLE_ROOM: return "Double";
    case DELUXE:      return "Deluxe";
    default:          return "Unknown";
    }
}

// Returns the price per night of each room type
double priceOfType(RoomType t) {
    switch (t) {
    case SINGLE:      return 3000;
    case DOUBLE_ROOM: return 5000;
    case DELUXE:      return 8000;
    default:          return 0;
    }
}

// Gives a new key, then increases the counter using a pointer
int generateGuestKey(int* counter) {
    int key = *counter;
    (*counter)++;
    return key;
}

// Finds a room by its number (nullptr means not found)
Room* findRoom(int number) {
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].number == number)
            return &rooms[i];
    }
    return nullptr;
}

// Finds a guest's room by their special key
Room* findRoomByKey(int key) {
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].isBooked && rooms[i].guestKey == key)
            return &rooms[i];
    }
    return nullptr;
}

// Prints one row of the room table
void printRoomRow(const Room& r) {
    cout << left << setw(7) << r.number
        << setw(9) << typeToString(r.type)
        << setw(9) << fixed << setprecision(0) << r.pricePerNight
        << setw(11) << (r.isBooked ? "Booked" : "Available");
    if (r.isBooked)
        cout << setw(7) << r.guestKey << r.guestName;
    else
        cout << setw(7) << "-" << "-";
    cout << "\n";
}

// Prints the column headings of the room table
void printTableHeader() {
    cout << "\n" << left << setw(7) << "Room" << setw(9) << "Type"
        << setw(9) << "Price" << setw(11) << "Status"
        << setw(7) << "Key" << "Guest\n";
    cout << string(58, '-') << "\n";
}

// Prints full details of one room
void printRoomDetails(const Room& r) {
    cout << fixed << setprecision(0);
    cout << "  Room number     : " << r.number << "\n";
    cout << "  Room type       : " << typeToString(r.type) << "\n";
    cout << "  Price per night : Rs " << r.pricePerNight << "\n";
    cout << "  Status          : " << (r.isBooked ? "Booked" : "Available") << "\n";
    if (r.isBooked) {
        cout << "  Guest key       : " << r.guestKey << "\n";
        cout << "  Guest name      : " << r.guestName << "\n";
        cout << "  Guest phone     : " << r.guestPhone << "\n";
        cout << "  Nights          : " << r.nights << "\n";
        cout << "  Total (no tax)  : Rs " << roomTotal(r.pricePerNight, r.nights) << "\n";
    }
}

// Removes guest info and makes the room free
void clearGuest(Room& r) {
    r.isBooked = false;
    r.guestKey = 0;
    r.guestName = "-";
    r.guestPhone = "-";
    r.nights = 0;
}

// ============================================================
//  File handling
// ============================================================

// Saves all data so it is not lost when the program closes
void saveData() {
    ofstream out(DATA_FILE);
    if (!out) {
        cout << "  Error: could not save data.\n";
        return;
    }
    // First line: number of rooms and next key, then each room
    out << roomCount << " " << nextGuestKey << "\n";
    for (int i = 0; i < roomCount; i++) {
        out << rooms[i].number << "\n"
            << rooms[i].type << "\n"
            << rooms[i].pricePerNight << "\n"
            << rooms[i].isBooked << "\n"
            << rooms[i].guestKey << "\n"
            << rooms[i].guestName << "\n"
            << rooms[i].guestPhone << "\n"
            << rooms[i].nights << "\n";
    }
    out.close();
}

// Loads saved data when the program starts
void loadData() {
    ifstream in(DATA_FILE);
    if (!in) return;   // no file yet on the first run

    // try/catch handles a damaged data file safely
    try {
        int count, typeNum;
        in >> count >> nextGuestKey;
        if (in.fail() || count < 0 || count > MAX_ROOMS)
            throw runtime_error("Data file is corrupted.");

        for (int i = 0; i < count; i++) {
            in >> rooms[i].number >> typeNum >> rooms[i].pricePerNight
                >> rooms[i].isBooked >> rooms[i].guestKey;
            in.ignore();
            getline(in, rooms[i].guestName);
            getline(in, rooms[i].guestPhone);
            in >> rooms[i].nights;
            if (in.fail())
                throw runtime_error("Data file is corrupted.");
            rooms[i].type = static_cast<RoomType>(typeNum);   // number to room type
        }
        roomCount = count;
    }
    catch (const exception& e) {
        cout << "  Warning: " << e.what() << " Starting with empty data.\n";
        roomCount = 0;
        nextGuestKey = 1001;
    }
    in.close();
}

// ============================================================
//  Main features
// ============================================================

// Add a new room
void addRoom() {
    if (roomCount >= MAX_ROOMS) {
        cout << "  Hotel is at maximum room capacity.\n";
        return;
    }
    // Room numbers must be unique
    int number = readInt("  Enter room number (1-999): ", 1, 999);
    if (findRoom(number) != nullptr) {
        cout << "  Room " << number << " already exists!\n";
        return;
    }
    cout << "  Room type: 1. Single (Rs 3000)  2. Double (Rs 5000)  3. Deluxe (Rs 8000)\n";
    int t = readInt("  Choose type: ", 1, 3);

    // Make the new room and add it to the array
    Room r;
    r.number = number;
    r.type = static_cast<RoomType>(t);
    r.pricePerNight = priceOfType(r.type);
    clearGuest(r);

    rooms[roomCount] = r;
    roomCount++;
    saveData();
    cout << "  Room " << number << " (" << typeToString(r.type)
        << ") added successfully.\n";
}

// Show all rooms
void showAllRooms() {
    if (roomCount == 0) {
        cout << "  No rooms added yet.\n";
        return;
    }
    printTableHeader();
    int booked = 0;
    for (int i = 0; i < roomCount; i++) {
        printRoomRow(rooms[i]);
        if (rooms[i].isBooked) booked++;
    }
    cout << "  Total rooms: " << roomCount << "  |  Booked: " << booked
        << "  |  Available: " << roomCount - booked << "\n";
}

// Search a room by number
void searchRoom() {
    int number = readInt("  Enter room number to search: ", 1, 999);
    Room* r = findRoom(number);
    if (r == nullptr) {
        cout << "  Room " << number << " does not exist.\n";
        return;
    }
    cout << "\n";
    printRoomDetails(*r);
}

// Delete a room (only if it is empty)
void deleteRoom() {
    int number = readInt("  Enter room number to delete: ", 1, 999);
    Room* r = findRoom(number);
    if (r == nullptr) {
        cout << "  Room not found.\n";
        return;
    }
    if (r->isBooked) {
        cout << "  Cannot delete: a guest is staying in this room. Check out first.\n";
        return;
    }
    int index = r - rooms;   // position of this room in the array
    for (int i = index; i < roomCount - 1; i++)
        rooms[i] = rooms[i + 1];   // shift the other rooms to fill the gap
    roomCount--;
    saveData();
    cout << "  Room " << number << " deleted.\n";
}

// Book a room and give the guest a special key
void bookRoom() {
    int number = readInt("  Enter room number to book: ", 1, 999);
    Room* r = findRoom(number);
    if (r == nullptr) {
        cout << "  Room not found.\n";
        return;
    }
    if (r->isBooked) {
        cout << "  Room is already booked by " << r->guestName << ".\n";
        return;
    }
    // Take guest details
    r->guestName = readText("  Guest name: ");
    r->guestPhone = readText("  Guest phone: ");
    r->nights = readInt("  Number of nights (1-30): ", 1, 30);
    // Pass the address of the counter to get a new key
    r->guestKey = generateGuestKey(&nextGuestKey);
    r->isBooked = true;
    saveData();

    cout << fixed << setprecision(0);
    cout << "\n  Booking confirmed!\n";
    cout << "  Guest special key (for verification) : " << r->guestKey
        << "  (keep this safe, it can be asked anytime)\n";
    cout << "  Room              : " << r->number << " (" << typeToString(r->type) << ")\n";
    cout << "  Price per night   : Rs " << r->pricePerNight << "\n";
    cout << "  Total for " << r->nights << " night(s): Rs "
        << roomTotal(r->pricePerNight, r->nights) << " (before discount and tax)\n";
    int d = discountPercent(r->nights);
    if (d > 0)
        cout << "  Long-stay discount: " << d << "% will be applied at check-out!\n";
}

// Search a guest by special key or name
void searchGuest() {
    cout << "  Search by: 1. Special key   2. Name\n";
    int option = readInt("  Choose: ", 1, 2);

    // Option 1 searches by key, option 2 by name
    if (option == 1) {
        int key = readInt("  Enter guest key: ", 1, 999999);
        Room* r = findRoomByKey(key);
        if (r == nullptr)
            cout << "  No guest with key " << key << " is staying here.\n";
        else {
            cout << "\n";
            printRoomDetails(*r);
        }
    }
    else {
        string name = readText("  Enter guest name: ");
        bool found = false;
        for (int i = 0; i < roomCount; i++) {
            if (rooms[i].isBooked && rooms[i].guestName == name) {
                cout << "\n";
                printRoomDetails(rooms[i]);
                found = true;
            }
        }
        if (!found)
            cout << "  No guest named " << name << " is staying here.\n";
    }
}

// Check out using the key and print the bill
void checkOut() {
    int key = readInt("  Enter guest special key for verification: ", 1, 999999);
    Room* r = findRoomByKey(key);
    if (r == nullptr) {
        cout << "  Invalid key. No guest found.\n";
        return;
    }
    // Discount first, then tax
    double roomCharges = roomTotal(r->pricePerNight, r->nights);
    int d = discountPercent(r->nights);
    double discount = roomCharges * d / 100.0;
    double afterDiscount = roomCharges - discount;
    double tax = afterDiscount * TAX_RATE;
    double total = afterDiscount + tax;

    // Print the bill
    cout << fixed << setprecision(2);
    cout << "\n  ============ BILL ============\n";
    cout << "  Guest key       : " << r->guestKey << "\n";
    cout << "  Guest name      : " << r->guestName << "\n";
    cout << "  Room            : " << r->number << " (" << typeToString(r->type) << ")\n";
    cout << "  Price per night : Rs " << r->pricePerNight << "\n";
    cout << "  Nights          : " << r->nights << "\n";
    cout << "  Room charges    : Rs " << roomCharges << "\n";
    cout << "  Discount (" << d << "%)  : - Rs " << discount << "\n";
    cout << "  Tax (16%)       : Rs " << tax << "\n";
    cout << "  TOTAL           : Rs " << total << "\n";
    cout << "  ==============================\n";

    // Free the room and save the change
    clearGuest(*r);
    saveData();
    cout << "  Check-out complete. Room " << r->number << " is now available.\n";
}

// Show room types and prices
void showPrices() {
    cout << "\n  Room Type    Price per night\n";
    cout << "  ----------------------------\n";
    // Loop through all three room types
    for (int t = SINGLE; t <= DELUXE; t++) {
        RoomType type = static_cast<RoomType>(t);
        cout << "  " << left << setw(13) << typeToString(type)
            << "Rs " << fixed << setprecision(0) << priceOfType(type) << "\n";
    }
    cout << "\n  Long-stay discount: 5+ nights = 10%, 10+ nights = 15%\n";
    cout << "  Tax: 16%\n";
}

// Report of booked rooms and expected income
void hotelReport() {
    if (roomCount == 0) {
        cout << "  No rooms added yet.\n";
        return;
    }
    // Count booked rooms and add up their bills
    int booked = 0;
    double expectedIncome = 0;
    for (int i = 0; i < roomCount; i++) {
        if (!rooms[i].isBooked)
            continue;                      // skip empty rooms
        booked++;
        double charges = roomTotal(rooms[i].pricePerNight, rooms[i].nights);
        double afterDiscount = charges - charges * discountPercent(rooms[i].nights) / 100.0;
        expectedIncome += afterDiscount * (1 + TAX_RATE);
    }
    double occupancy = (double)booked / roomCount * 100;   // percentage of rooms booked

    cout << fixed << setprecision(1);
    cout << "\n  ======== HOTEL REPORT ========\n";
    cout << "  Total rooms      : " << roomCount << "\n";
    cout << "  Booked rooms     : " << booked << "\n";
    cout << "  Available rooms  : " << roomCount - booked << "\n";
    cout << "  Occupancy        : " << occupancy << "%\n";
    cout << setprecision(2);
    cout << "  Expected income  : Rs " << expectedIncome << "\n";
    cout << "  ==============================\n";
}

// ============================================================
//  Main menu
// ============================================================
// The program starts here
int main() {
    // Load old records first
    loadData();
    int choice;

    // Show the menu again and again until the user enters 0
    do {
        cout << "\n======================================\n";
        cout << "       HOTEL MANAGEMENT SYSTEM\n";
        cout << "======================================\n";
        cout << "  1. Add Room\n";
        cout << "  2. Show All Rooms\n";
        cout << "  3. Search Room\n";
        cout << "  4. Delete Room\n";
        cout << "  5. Book Room (Add Guest)\n";
        cout << "  6. Search Guest\n";
        cout << "  7. Check-out & Bill\n";
        cout << "  8. Room Types & Prices\n";
        cout << "  9. Hotel Report\n";
        cout << "  0. Exit\n";
        choice = readInt("  Enter choice: ", 0, 9);

        // Run the function for the chosen option
        switch (choice) {
        case 1: addRoom();      break;
        case 2: showAllRooms(); break;
        case 3: searchRoom();   break;
        case 4: deleteRoom();   break;
        case 5: bookRoom();     break;
        case 6: searchGuest();  break;
        case 7: checkOut();     break;
        case 8: showPrices();   break;
        case 9: hotelReport();  break;
        case 0: cout << "  Data saved. Goodbye!\n"; break;
        }
    } while (choice != 0);

    return 0;
}
