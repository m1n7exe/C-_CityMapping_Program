
#include "tinyfiledialogs.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <utility>   // for pair

#include <thread>
#include <chrono>





using namespace std;


const string RESET = "\033[0m";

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

double calculateACC(int cityID,
                    const vector<vector<int>>& cityGrid,
                    const vector<vector<int>>& cloudRawGrid);

vector<pair<int,int>> getCityCells(int cityID,
                                   const vector<vector<int>>& cityGrid);


void loadPressureRawData(const Config& cfg,
                         vector<vector<int>>& pressureRawGrid);



//helper functions

char accToLMH(double acc) // this is just to help display on the summary report
{
    if (acc < 35) return 'L';
    else if (acc < 65) return 'M';
    else return 'H';
}

int calculateRainProb(char ap, char acc)
{
    if (ap == 'L' && acc == 'H') return 90;
    else if (ap == 'L' && acc == 'M') return 80;
    else if (ap == 'L' && acc == 'L') return 70;
    else if (ap == 'M' && acc == 'H') return 60;
    else if (ap == 'M' && acc == 'M') return 50;
    else if (ap == 'M' && acc == 'L') return 40;
    else if (ap == 'H' && acc == 'H') return 30;
    else if (ap == 'H' && acc == 'M') return 20;
    else if (ap == 'H' && acc == 'L') return 10;
    else return 0; // fallback
}


void displayRainASCII(int prob)
{
    if (prob >= 90)
        cout << "~~~~\n~~~~~\n    \\\\\\\\\n";
    else if (prob >= 80)
        cout << "~~~~\n~~~~~\n    \\\\\\\\n";
    else if (prob >= 70)
        cout << "~~~~\n~~~~~\n    \\\\\n";
    else if (prob >= 60)
        cout << "~~~~\n~~~~~\n    \\\\n";
    else if (prob >= 50)
        cout << "~~~~\n~~~~~\n    \\\n";
    else if (prob >= 40)
        cout << "~~~\n~~~~~\n";
    else if (prob >= 30)
        cout << "~~~\n~~~~\n";
    else if (prob >= 20)
        cout << "~~\n~~~\n";
    else if (prob >= 10)
        cout << "~\n~~\n";
    else
        cout << "(No rain expected)\n";
}



string promptConfigGUI()
{
    const char* input = tinyfd_inputBox(
        "Enter Config File",
        "Type the config filename (e.g. config.txt):",
        "config.txt"
    );

    if (!input) return "";
    return string(input);
}

string colorForValue(int v)
{
    if (v <= 2) return "\033[34m";      // Blue (low)
    else if (v <= 5) return "\033[32m"; // Green (medium)
    else if (v <= 7) return "\033[33m"; // Yellow (high)
    else return "\033[31m";            // Red (very high)
}

string promptSaveFilename()
{
    const char* input = tinyfd_inputBox(
        "Save Forecast",
        "Enter filename to save (e.g. forecast.txt):",
        "7day_forecast_report.txt"
    );
    if (!input) return "";
    return string(input);
}

// helper function ends here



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
			int val = cityGrid[gridY][gridX];
			cout << colorForValue(val) << setw(3) << val << RESET;

			//cout << setw(3) << cityGrid[gridY][gridX];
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

void displayCityMap(const Config& cfg,
                    const vector<vector<int>>& grid,
                    ostream& out)
{
    int dataWidth  = cfg.gridX_end - cfg.gridX_start + 1;
    int dataHeight = cfg.gridY_end - cfg.gridY_start + 1;
    int width  = dataWidth + 2;
    int height = dataHeight + 2;

    for (int y = height - 1; y >= 0; y--)
    {
        if (y == height - 1 || y == 0)
            out << "    ";
        else
            out << setw(3) << (cfg.gridY_start + y - 1) << " ";

        for (int x = 0; x < width; x++)
        {
            if (x == 0 || x == width - 1 ||
                y == 0 || y == height - 1)
                out << setw(3) << "#";
            else
            {
                int gx = x - 1;
                int gy = y - 1;
                out << setw(3) << grid[gy][gx];
            }
        }
        out << "\n";
    }

    out << "       ";
    for (int x = cfg.gridX_start; x <= cfg.gridX_end; x++)
        out << setw(3) << x;
    out << "\n";
}


void displayNumericMap(const Config& cfg,
                       const vector<vector<int>>& grid)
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
                cout << setw(3) << "#";
            else
            {
                int gx = x - 1;
                int gy = y - 1;
                int val = grid[gy][gx];
                //cout << setw(3) << grid[gy][gx];  // show zeros
                
                cout << colorForValue(val)
				 << setw(3) << val
				 << RESET;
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
}
void loadCloudData(const Config& cfg,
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

void loadCloudRawData(const Config& cfg,
                      vector<vector<int>>& cloudRawGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;
    cloudRawGrid.assign(height, vector<int>(width, 0));

    ifstream infile(cfg.cloudFile);
    string line;

    while (getline(infile, line))
    {
        int x, y, value;
        char ch;
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridY >= 0 && gridY < height &&
            gridX >= 0 && gridX < width)
        {
            cloudRawGrid[gridY][gridX] = value;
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

void loadPressureRawData(const Config& cfg,
                         vector<vector<int>>& pressureRawGrid)
{
    int width  = cfg.gridX_end - cfg.gridX_start + 1;
    int height = cfg.gridY_end - cfg.gridY_start + 1;
    pressureRawGrid.assign(height, vector<int>(width, 0));

    ifstream infile(cfg.pressureFile);   // use pressure file
    string line;
    while (getline(infile, line))
    {
        int x, y, value;
        char ch;
        stringstream ss(line);
        ss >> ch >> x >> ch >> y >> ch >> ch >> value;

        int gridX = x - cfg.gridX_start;
        int gridY = y - cfg.gridY_start;

        if (gridY >= 0 && gridY < height &&
            gridX >= 0 && gridX < width)
        {
            pressureRawGrid[gridY][gridX] = value;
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



double calculateACC(int cityID,
                    const vector<vector<int>>& cityGrid,
                    const vector<vector<int>>& cloudRawGrid)
{
    int rows = cityGrid.size();
    int cols = cityGrid[0].size();

    int minX = cols, minY = rows, maxX = -1, maxY = -1;

    // 1. Find bounding box of the city
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            if (cityGrid[y][x] == cityID) {
                minX = min(minX, x);
                maxX = max(maxX, x);
                minY = min(minY, y);
                maxY = max(maxY, y);
            }
        }
    }

    if (maxX == -1) return 0.0; // city not found

    // 2. Expand bounding box by 1 cell in all directions
    minX = max(0, minX - 1);
    minY = max(0, minY - 1);
    maxX = min(cols - 1, maxX + 1);
    maxY = min(rows - 1, maxY + 1);

    // 3. Sum raw cloud values inside that area
    int sum = 0;
    int count = 0;

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            sum += cloudRawGrid[y][x];
            count++;
        }
    }

    if (count == 0) return 0.0;
    return static_cast<double>(sum) / count;
}


double calculateAP(int cityID,
                   const vector<vector<int>>& cityGrid,
                   const vector<vector<int>>& pressureRawGrid)
{
    int rows = cityGrid.size();
    int cols = cityGrid[0].size();
    int minX = cols, minY = rows, maxX = -1, maxY = -1;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            if (cityGrid[y][x] == cityID) {
                minX = min(minX, x);
                maxX = max(maxX, x);
                minY = min(minY, y);
                maxY = max(maxY, y);
            }
        }
    }

    if (maxX == -1) return 0.0;

    minX = max(0, minX - 1);
    minY = max(0, minY - 1);
    maxX = min(cols - 1, maxX + 1);
    maxY = min(rows - 1, maxY + 1);

    int sum = 0, count = 0;
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            sum += pressureRawGrid[y][x];
            count++;
        }
    }

    return (count == 0) ? 0.0 : static_cast<double>(sum) / count;
}


void displayMenu() {

	string studentID = "10279744";
	string studentName = "Min Pyae Thar";
	
	cout << "\n";
	cout << "====================================\n";


	cout << "Student ID	: " << studentID << endl;
	cout << "Student Name    : " << studentName << endl;
	
	cout << "====================================\n";

    cout << "\n========== Welcome to Weather Information Processing and Predicting System! ==========\n";
    cout << "\n";
    cout << "1) 	Read and process configuration file\n";
    cout << "2) 	Display city map\n";
    cout << "3) 	Display cloud coverage map (cloudiness index)\n";
    cout << "4) 	Display cloud coverage map (LMH symbols)\n";
    cout << "5) 	Display atmospheric pressure map (pressure index)\n";
    cout << "6) 	Display atmospheric pressure map (LMH symbols)\n";
    cout << "7) 	Show Weather Forecast Summary Report\n";
    cout << "8) 	Predict Weather Forecast for the next 7 Days\n";
    cout << "9) 	Save Full 7 Day Weather Prediction Report\n";
    cout << "10)	Quit\n";
    cout << "====================================\n";
    cout << "Enter your choice: ";
}

//Advnace Feature

void simulateStep(vector<vector<int>>& cloud,
                  vector<vector<int>>& pressure)
{
    int h = cloud.size();
    int w = cloud[0].size();
    auto nextCloud = cloud;
    auto nextPressure = pressure;

    double D = 0.2;   // diffusion constant
    double k = 0.05;  // pressure → cloud factor
    double m = 0.03;  // cloud → pressure factor

    for(int y = 1; y < h-1; y++) {
        for(int x = 1; x < w-1; x++) {

            // Diffusion (heat equation)
            int laplacian =
                cloud[y-1][x] + cloud[y+1][x] +
                cloud[y][x-1] + cloud[y][x+1] -
                4 * cloud[y][x];

            nextCloud[y][x] = cloud[y][x] + D * laplacian;

            // Pressure affects cloud (smooth)
            nextCloud[y][x] += k * (50 - pressure[y][x]);

            // Cloud affects pressure (smooth)
            nextPressure[y][x] += m * (50 - cloud[y][x]);

            // Clamp
            nextCloud[y][x] = max(0, min(100, nextCloud[y][x]));
            nextPressure[y][x] = max(0, min(100, nextPressure[y][x]));
        }
    }

    cloud = nextCloud;
    pressure = nextPressure;
}

vector<vector<int>> rawToIndex(const vector<vector<int>>& raw)
{
    int h = raw.size(), w = raw[0].size();
    vector<vector<int>> idx(h, vector<int>(w));

    for(int y = 0; y < h; y++)
        for(int x = 0; x < w; x++)
            idx[y][x] = min(9, raw[y][x] / 10);

    return idx;
}

void predictNDays(int days,
                  vector<vector<int>> cloudRaw,
                  vector<vector<int>> pressureRaw,
                  const vector<vector<int>>& cityGrid,
                  const Config& cfg)
{
    for(int d = 1; d <= days; d++)
    {
        system("clear");
        simulateStep(cloudRaw, pressureRaw);

        cout << "\n=== Day " << d << " Forecast (Cloud Index Map) ===\n";
        auto cloudIdx = rawToIndex(cloudRaw);
        displayCityMap(cfg, cloudIdx);

        cout << "\n--- City Weather Summary ---\n";

        // Adjust this range based on how many cities you have
        for (int cityID = 1; cityID <= 3; cityID++)
        {
            double acc = calculateACC(cityID, cityGrid, cloudRaw);
            double ap  = calculateAP(cityID, cityGrid, pressureRaw);

            cout << "City ID " << cityID << "\n";
            cout << "  ACC: " << fixed << setprecision(2) << acc << "\n";
            cout << "  AP : " << fixed << setprecision(2) << ap << "\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        
        
    }
}
/*
// without os stream

void predictNDaysInstant(int days,
                         vector<vector<int>> cloudRaw,
                         vector<vector<int>> pressureRaw,
                         const vector<vector<int>>& cityGrid,
                         const Config& cfg)
{
    for(int d = 1; d <= days; d++)
    {
        simulateStep(cloudRaw, pressureRaw);

        cout << "\n=== Day " << d << " Forecast (Cloud Index Map) ===\n";
        auto cloudIdx = rawToIndex(cloudRaw);
        displayCityMap(cfg, cloudIdx);

        cout << "\n--- City Weather Summary ---\n";
        for (int cityID = 1; cityID <= 3; cityID++)
        {
            double acc = calculateACC(cityID, cityGrid, cloudRaw);
            double ap  = calculateAP(cityID, cityGrid, pressureRaw);
            cout << "City ID " << cityID << "\n";
            cout << "  ACC: " << fixed << setprecision(2) << acc << "\n";
            cout << "  AP : " << fixed << setprecision(2) << ap << "\n";
        }
    }
}

*/
void predictNDaysInstant(int days,
                         vector<vector<int>> cloudRaw,
                         vector<vector<int>> pressureRaw,
                         const vector<vector<int>>& cityGrid,
                         const Config& cfg,
                         ostream& out)
{
    for(int d = 1; d <= days; d++)
    {
        simulateStep(cloudRaw, pressureRaw);

        out << "\n=== Day " << d << " Forecast (Cloud Index Map) ===\n";
        auto cloudIdx = rawToIndex(cloudRaw);
        displayCityMap(cfg, cloudIdx, out);

        out << "\n--- City Weather Summary ---\n";
        for (int cityID = 1; cityID <= 3; cityID++)
        {
            double acc = calculateACC(cityID, cityGrid, cloudRaw);
            double ap  = calculateAP(cityID, cityGrid, pressureRaw);

            out << "City ID " << cityID << "\n";
            out << fixed << setprecision(2);
            out << "  ACC: " << acc << "\n";
            out << "  AP : " << ap << "\n";
        }
    }
}






	
int main() {

	int choice;
	Config cfg;
	vector<vector<int>> cityGrid;
	vector<vector<int>> cloudIndexGrid;
	vector<vector<char>> cloudGridLMH;
	vector<vector<int>> pressureIndexGrid;
	vector<vector<char>> pressureLMHGrid;
	
	vector<vector<int>> cloudRawGrid;
	vector<vector<int>> pressureRawGrid;

    do {
    displayMenu();
    cin >> choice;
     switch (choice) {
            case 1:
            {
            	string userFile = promptConfigGUI();
				if (!userFile.empty()) {
					cfg = readConfig(userFile);
				}

						
            	cout << "Loading configuration...\n";	
                cout << "Reading config...\n";
                cfg = readConfig("config.txt");
                loadCityData(cfg, cityGrid);
                loadCloudData(cfg, cloudIndexGrid);
                loadCloudLMH(cfg, cloudGridLMH);
                loadPressureData(cfg, pressureIndexGrid);
                loadPressureLMH(cfg, pressureLMHGrid);
	
				loadCloudRawData(cfg, cloudRawGrid);
				loadPressureRawData(cfg, pressureRawGrid);

			}	
				


               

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
                displayNumericMap(cfg, cloudIndexGrid);

                break;
                
            case 4:
            	cout << "Display cloud coverage map (LMH Symbols) \n ";
            	displayCityMap(cfg, cloudGridLMH);

            	break;
            	
            
            case 5:
            	cout << "Display Atmospheric pressure map (pressure index) \n";
            	displayNumericMap(cfg, pressureIndexGrid);
            	break;
            	
            case 6:
            	cout << "Display atmospheric pressure map (LMH symbols) \n ";
            	displayCityMap(cfg, pressureLMHGrid);

            	break;
            	
            case 7:
            	cout << "------------------------------ \n "; 
            	cout << "Weather Forecast Sumary Report \n "; 
            	cout << "------------------------------ \n "; 
				
				
				for (int cityID = 1; cityID <= 3; cityID++)  // range if needed
				{
					string cityName;
					if (cityID == 1) cityName = "Small_City";
					else if (cityID == 2) cityName = "Middle_City";
					else if (cityID == 3) cityName = "Big_City";

					double acc = calculateACC(cityID, cityGrid, cloudRawGrid);
					char accLMH = accToLMH(acc);

					double ap = calculateAP(cityID, cityGrid, pressureRawGrid);
					char apLMH = accToLMH(ap);   // same thresholds, reuse function

					int rainProb = calculateRainProb(apLMH, accLMH);
					
					cout << "\nCity Name : " << cityName << endl;
					cout << "City ID   : " << cityID << endl;
					cout << fixed << setprecision(2);
					cout << "Ave. Cloud Cover (ACC)      : " << acc << " (" << accLMH << ")\n";
					cout << "Ave. Atmospheric Pressure  : " << ap  << " (" << apLMH  << ")\n";
					

					cout << "Probability of Rain          : " << rainProb << "%\n";
					displayRainASCII(rainProb);

				}

            	break;
            
            case 8:
            	cout << "Predicting Weather for the next 7 days";
            	//predictNDays(7, cloudRawGrid, pressureRawGrid, cfg);
            	predictNDays(7, cloudRawGrid, pressureRawGrid, cityGrid, cfg);
            	
            	cout << "\nPress ENTER to show full 7-day summary...";
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				cin.get();

            	cout << "\nShowing full 7-day forecast summary:\n";
				//predictNDaysInstant(7, cloudRawGrid, pressureRawGrid, cityGrid, cfg);
				predictNDaysInstant(7, cloudRawGrid, pressureRawGrid, cityGrid, cfg, cout);

            	break;	
            case 9:
            	{
				    string filename = promptSaveFilename();
					if (filename.empty()) {
						cout << "Save cancelled.\n";
						break;
					}

					ofstream fout(filename);
					if (!fout)
					{
						cout << "Error: Could not create file.\n";
						break;
					}

					fout << "===============================\n";
					fout << "  7-Day Weather Forecast Report\n";
					fout << "===============================\n";

					predictNDaysInstant(7, cloudRawGrid, pressureRawGrid, cityGrid, cfg, fout);

					fout.close();
					cout << "Forecast saved to " << filename << "\n";
					
			}
            	break;

            default:
                cout << "Invalid choice. Try again. \n";
        }

    } while (choice != 9);
    
    
    return 0;

   
}
