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
