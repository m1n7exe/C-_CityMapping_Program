#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>


using namespace std;



struct Config {
    int gridX_start = 0, gridX_end = 0;
    int gridY_start = 0, gridY_end = 0;
    std::string cityFile;
    std::string cloudFile;
    std::string pressureFile;
};


struct City {
	int x;
	int y;
	int value;
	string name;

};


Config readConfig(const std::string& filename) {
    Config cfg;
    std::ifstream infile(filename);
    std::string line;

    while (std::getline(infile, line)) {
        // skip comments and empty lines
        if (line.empty() || line.find("//") == 0)
            continue;

        // find '='
        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos)
            continue;

        std::string key = line.substr(0, eqPos);
        std::string value = line.substr(eqPos + 1);

        // remove possible spaces
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);

        if (key == "GridX_IdxRange") {
            size_t dash = value.find('-');
            cfg.gridX_start = std::stoi(value.substr(0, dash));
            cfg.gridX_end = std::stoi(value.substr(dash + 1));
        } else if (key == "GridY_IdxRange") {
            size_t dash = value.find('-');
            cfg.gridY_start = std::stoi(value.substr(0, dash));
            cfg.gridY_end = std::stoi(value.substr(dash + 1));
        } else if (key == "citylocation.txt") {
            cfg.cityFile = value;
        } else if (key == "cloudcover.txt") {
            cfg.cloudFile = value;
        } else if (key == "pressure.txt") {
            cfg.pressureFile = value;
        }
    }

    return cfg;
}



void displayCityMap(const Config& cfg)
{
    int dataWidth  = cfg.gridX_end - cfg.gridX_start + 1;
    int dataHeight = cfg.gridY_end - cfg.gridY_start + 1;

    int width  = dataWidth + 2;   // borders
    int height = dataHeight + 2;  // borders

    // ===== GRID (top → bottom) =====
    for (int y = height - 1; y >= 0; y--)
    {
        // ----- Y-axis labels -----
        if (y == height - 1 || y == 0)
        {
            // border rows → no label
            cout << "    ";
        }
        else
        {
            int yLabel = cfg.gridY_start + (y - 1);
            cout << setw(3) << yLabel << " ";
        }

        // ----- Grid row -----
        for (int x = 0; x < width; x++)
        {
            if (x == 0 || x == width - 1 ||
                y == 0 || y == height - 1)
                cout << setw(3) << "#";
            else
                cout << setw(3) << " ";
        }
        cout << endl;
    }

    // ===== X-axis labels (BOTTOM) =====
    cout << "       ";
    for (int x = cfg.gridX_start; x <= cfg.gridX_end; x++)
        cout << setw(3) << x;
    cout << endl;
}


void displayMenu() {
    cout << "\n========== Weather System ==========\n";
    cout << "1. Read and process configuration file\n";
    cout << "2. Display city map\n";
    cout << "3. Display cloud coverage map (cloudiness index)\n";
    cout << "4. Display cloud coverage map (LMH symbols)\n";
    cout << "5. Display atmospheric pressure map (pressure index)\n";
    cout << "6. Display atmospheric pressure map (LMH symbols)\n";
    cout << "7. Show weather forecast summary report\n";
    cout << "8. Quit\n";
    cout << "9. Test\n";
    cout << "====================================\n";
    cout << "Enter your choice: ";
}
	
int main() {

	int choice;
	Config cfg;

    do {
    displayMenu();
    cin >> choice;
     switch (choice) {
            case 1:
                cout << "Reading config...\n";
                cfg = readConfig("config.txt");
				//configLoaded = true;
				//feature that might be helpful to check if the config is loaded, ignore for 				now

				cout << "Configuration loaded.\n";
				cout << "Grid X: " << cfg.gridX_start << " - " << cfg.gridX_end << "\n";
				cout << "Grid Y: " << cfg.gridY_start << " - " << cfg.gridY_end << "\n";
				cout << "City file: " << cfg.cityFile << "\n";
				cout << "Cloud file: " << cfg.cloudFile << "\n";
				cout << "Pressure file: " << cfg.pressureFile << "\n";
						    break;

            case 2:
                cout << "Displaying city map...\n";
                // displayCityMap();
                cout << "Displaying city map...\n";
    	        displayCityMap(cfg);
                break;

            case 3:
                cout << "Displaying cloud coverage map (cloudiness index) \n";
                // displayCloudCoverage();
                break;
                
            case 4:
            	cout << "Display cloud coverage map (LMH Symbols) \n ";
            	break;
            
            case 5:
            	cout << "Display Atmospheric pressure map (pressure index) \n";
            	break;
            	
            case 6:
            	cout << "Display atmospheric pressure map (LMH symbols) \n ";
            	break;
            	
            case 7:
            	cout << "Show weather forecast summary report \n "; 
            	break;
            	
            case 8:
            	cout << "Quit  \n";
            	break;

            default:
                cout << "Invalid choice. Try again. \n";
        }

    } while (choice != 9);
    
    
    return 0;

   
}
