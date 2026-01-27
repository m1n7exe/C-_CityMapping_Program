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

//function prototype
void displayCityMap(const Config& cfg,
                    const vector<vector<int>>& cityGrid);
                    
void displayCityMap(const Config& cfg,
                    const vector<vector<char>>& grid);
                    
 


void displayCityMap(const Config& cfg);

void loadCloudLMH(const Config& cfg,
                  vector<vector<char>>& cloudIndexGrid);



void displayMenu();


Config readConfig(const std::string& filename)
{
    Config cfg;
    std::ifstream infile(filename);
    std::string line;

    while (std::getline(infile, line))
    {
        // skip comments and empty lines
        if (line.empty() || line.find("//") == 0)
            continue;

        // trim whitespace
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        size_t eqPos = line.find('=');

        // ---------- CASE 1: key=value ----------
        if (eqPos != std::string::npos)
        {
            string key   = line.substr(0, eqPos);
            string value = line.substr(eqPos + 1);

            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);

            if (key == "GridX_IdxRange") {
                size_t dash = value.find('-');
                cfg.gridX_start = stoi(value.substr(0, dash));
                cfg.gridX_end   = stoi(value.substr(dash + 1));
            }
            else if (key == "GridY_IdxRange") {
                size_t dash = value.find('-');
                cfg.gridY_start = stoi(value.substr(0, dash));
                cfg.gridY_end   = stoi(value.substr(dash + 1));
            }
        }
        // ---------- CASE 2: bare filenames ----------
        else
        {
            if (line == "citylocation.txt")
                cfg.cityFile = line;
            else if (line == "cloudcover.txt")
                cfg.cloudFile = line;
            else if (line == "pressure.txt")
                cfg.pressureFile = line;
        }
    }
    return cfg;
}




void displayCityMap(const Config& cfg,
                    const vector<vector<int>>& cityGrid)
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
		{
			int gridX = x - 1;   // remove left border
			int gridY = y - 1;   // remove bottom border

			if (gridY >= 0 && gridY < cityGrid.size() &&
				gridX >= 0 && gridX < cityGrid[0].size() &&
				cityGrid[gridY][gridX] != 0)
			{
				cout << setw(3) << cityGrid[gridY][gridX];
			}
			else
			{
				cout << setw(3) << " ";
			}
		}

        }
        cout << endl;
    }

    // ===== X-axis labels (BOTTOM) =====
    cout << "       ";
    for (int x = cfg.gridX_start; x <= cfg.gridX_end; x++)
        cout << setw(3) << x;
    cout << endl;
}
void displayCityMap(const Config& cfg,
                    const vector<vector<char>>& grid)
{
    int dataWidth  = cfg.gridX_end - cfg.gridX_start + 1;
    int dataHeight = cfg.gridY_end - cfg.gridY_start + 1;

    int width  = dataWidth + 2;
    int height = dataHeight + 2;

    for (int y = height - 1; y >= 0; y--)
    {
        if (y == height - 1 || y == 0)
            cout << "    ";
        else
            cout << setw(3) << (cfg.gridY_start + y - 1) << " ";

        for (int x = 0; x < width; x++)
        {
            if (x == 0 || x == width - 1 ||
                y == 0 || y == height - 1)
            {
                cout << setw(3) << "#";
            }
            else
            {
                int gx = x - 1;
                int gy = y - 1;

                if (gy < grid.size() && gx < grid[0].size())
                    cout << setw(3) << grid[gy][gx];
                else
                    cout << setw(3) << " ";
            }
        }
        cout << endl;
    }

    cout << "       ";
    for (int x = cfg.gridX_start; x <= cfg.gridX_end; x++)
        cout << setw(3) << x;
    cout << endl;
}



void loadCityData(const Config& cfg,
                  vector<vector<int>>& cityGrid)
{
    int dataWidth  = cfg.gridX_end - cfg.gridX_start + 1;
    int dataHeight = cfg.gridY_end - cfg.gridY_start + 1;
    cityGrid.assign(dataHeight, vector<int>(dataWidth, 0));

    ifstream cityFile(cfg.cityFile);
    string line;

    while (getline(cityFile, line)) {
        int x, y, value;
        char ch;
        string name;

        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value >> ch;
        getline(ss, name);

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridY >= 0 && gridY < cityGrid.size() &&
            gridX >= 0 && gridX < cityGrid[0].size()) {
            cityGrid[gridY][gridX] = value;
        }
    }
}void loadCloudData(const Config& cfg,
                   vector<vector<int>>& cloudGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;

    cloudGrid.assign(height, vector<int>(width, 0));

    ifstream infile(cfg.cloudFile);
    string line;

    while (getline(infile, line))
    {
        int x, y, value;
        char ch;

        // [x, y]-value
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int cloudIndex = value / 10;
        if (cloudIndex > 9) cloudIndex = 9;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridY >= 0 && gridY < height &&
            gridX >= 0 && gridX < width)
        {
            cloudGrid[gridY][gridX] = cloudIndex;
        }
    }
}

void loadCloudLMH(const Config& cfg,
                  vector<vector<char>>& cloudIndexGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;

    // Initialize grid with blank spaces
    cloudIndexGrid.assign(height, vector<char>(width, ' '));

    ifstream file(cfg.cloudFile);
    string line;

    while (getline(file, line))
    {
        int x, y, value;
        char ch;

        // Format: [x, y]-value
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridX < 0 || gridX >= width ||
            gridY < 0 || gridY >= height)
            continue;

        // Convert value to L / M / H
        char symbol;
        if (value < 35)
            symbol = 'L';
        else if (value < 65)
            symbol = 'M';
        else
            symbol = 'H';

        cloudIndexGrid[gridY][gridX] = symbol;
    }
}

void loadPressureData(const Config& cfg,
                      vector<vector<int>>& pressureGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;

    pressureGrid.assign(height, vector<int>(width, 0));

    ifstream infile(cfg.pressureFile);
    string line;

    while (getline(infile, line))
    {
        int x, y, value;
        char ch;

        // Format: [x, y]-value
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int pressureIndex = value / 10;
        if (pressureIndex > 9) pressureIndex = 9;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridY >= 0 && gridY < height &&
            gridX >= 0 && gridX < width)
        {
            pressureGrid[gridY][gridX] = pressureIndex;
        }
    }
}

void loadPressureLMH(const Config& cfg,
                     vector<vector<char>>& pressureLMHGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;

    // Initialize grid with blank spaces
    pressureLMHGrid.assign(height, vector<char>(width, ' '));

    ifstream file(cfg.pressureFile);   // ⭐ use pressure file
    string line;

    while (getline(file, line))
    {
        int x, y, value;
        char ch;

        // Format: [x, y]-value
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridX < 0 || gridX >= width ||
            gridY < 0 || gridY >= height)
            continue;

        // Convert pressure value to L / M / H
        char symbol;
        if (value < 35)
            symbol = 'L';
        else if (value < 65)
            symbol = 'M';
        else
            symbol = 'H';

        pressureLMHGrid[gridY][gridX] = symbol;
    }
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
	vector<vector<int>> cityGrid;
	vector<vector<int>> cloudIndexGrid;
	vector<vector<char>> cloudGridLMH;
	vector<vector<int>> pressureIndexGrid;
	vector<vector<char>> pressureLMHGrid;






    do {
    displayMenu();
    cin >> choice;
     switch (choice) {
            case 1:
                cout << "Reading config...\n";
                cfg = readConfig("config.txt");
                loadCityData(cfg, cityGrid);
                loadCloudData(cfg, cloudIndexGrid);
                loadCloudLMH(cfg, cloudGridLMH);
                loadPressureData(cfg, pressureIndexGrid);
                loadPressureLMH(cfg, pressureLMHGrid);


               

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
    	        displayCityMap(cfg, cityGrid);
                break;

            case 3:
                cout << "Displaying cloud coverage map (cloudiness index) \n";
                // displayCloudCoverage();
                displayCityMap(cfg, cloudIndexGrid);

                break;
                
            case 4:
            	cout << "Display cloud coverage map (LMH Symbols) \n ";
            	displayCityMap(cfg, cloudGridLMH);

            	break;
            	
            
            case 5:
            	cout << "Display Atmospheric pressure map (pressure index) \n";
            	displayCityMap(cfg, pressureIndexGrid);
            	break;
            	
            case 6:
            	cout << "Display atmospheric pressure map (LMH symbols) \n ";
            	displayCityMap(cfg, pressureLMHGrid);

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
