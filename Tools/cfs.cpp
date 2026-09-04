#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cstring>
#include <iomanip>

#include "cfs.hpp"

using namespace std;

//=========================================================
// Globals
//=========================================================

static std::fstream gImage;

static CFSSuperblock gSuperblock;

static uint32_t gCurrentDirectorySector = CFS_ROOT_DIRECTORY_SECTOR;

static std::string gCurrentPath = "\\";

//=========================================================
// Helpers
//=========================================================

bool OpenImage(const std::string& imageName)
{
    gImage.open(imageName,
        ios::binary |
        ios::in |
        ios::out);

    return gImage.is_open();
}

void CloseImage()
{
    if (gImage.is_open())
        gImage.close();
}

bool ReadSector(uint32_t sector, void* buffer)
{
    gImage.seekg(sector * CFS_SECTOR_SIZE);

    if (!gImage.read(reinterpret_cast<char*>(buffer), CFS_SECTOR_SIZE))
        return false;

    return true;
}

bool WriteSector(uint32_t sector, const void* buffer)
{
    gImage.seekp(sector * CFS_SECTOR_SIZE);

    if (!gImage.write(reinterpret_cast<const char*>(buffer), CFS_SECTOR_SIZE))
        return false;

    gImage.flush();

    return true;
}

bool LoadSuperblock()
{
    if (!ReadSector(CFS_SUPERBLOCK_SECTOR, &gSuperblock))
        return false;

    if (memcmp(gSuperblock.magic, "CFS1", 4))
        return false;

    if (gSuperblock.signature != CFS_SIGNATURE)
        return false;

    return true;
}

void SaveSuperblock()
{
    WriteSector(CFS_SUPERBLOCK_SECTOR, &gSuperblock);
}

void PrintPrompt()
{
    cout << "CFS:" << gCurrentPath << "> ";
}

//=========================================================
// Formatting
//=========================================================

bool FormatImage()
{
    gImage.seekg(0, ios::end);

    uint64_t imageSize = gImage.tellg();

    memset(&gSuperblock, 0, sizeof(gSuperblock));

    memcpy(gSuperblock.magic, "CFS1", 4);

    gSuperblock.version = CFS_VERSION;
    gSuperblock.bytesPerSector = CFS_SECTOR_SIZE;

    gSuperblock.totalSectors =
        imageSize / CFS_SECTOR_SIZE;

    gSuperblock.rootDirectorySector =
        CFS_ROOT_DIRECTORY_SECTOR;

    gSuperblock.firstFreeSector =
        CFS_FIRST_FREE_SECTOR;

    strcpy(
        gSuperblock.message,
        "This File System is not supported by Microsoft Windows."
    );

    gSuperblock.signature =
        CFS_SIGNATURE;

    WriteSector(
        CFS_SUPERBLOCK_SECTOR,
        &gSuperblock
    );

    //-----------------------------------------------------

    CFSDirectory root{};
    CFSDirectory empty{};

    strcpy(root.entries[0].name, "System");
    root.entries[0].attributes = CFS_DIRECTORY;
    root.entries[0].firstSector = 34;

    strcpy(root.entries[1].name, "Programs");
    root.entries[1].attributes = CFS_DIRECTORY;
    root.entries[1].firstSector = 35;

    strcpy(root.entries[2].name, "UserData");
    root.entries[2].attributes = CFS_DIRECTORY;
    root.entries[2].firstSector = 36;

    WriteSector(33, &root);
    WriteSector(34, &empty);
    WriteSector(35, &empty);
    WriteSector(36, &empty);

    cout << "Image formatted successfully.\n";

    gCurrentDirectorySector =
        CFS_ROOT_DIRECTORY_SECTOR;

    gCurrentPath = "\\";

    return true;
}

//=========================================================
// Information
//=========================================================

void PrintInfo()
{
    cout << "\n";

    cout << "Filesystem : CFS v"
         << gSuperblock.version
         << "\n";

    cout << "Sector Size : "
         << gSuperblock.bytesPerSector
         << "\n";

    cout << "Total Sectors : "
         << gSuperblock.totalSectors
         << "\n";

    cout << "Root Sector : "
         << gSuperblock.rootDirectorySector
         << "\n";

    cout << "First Free Sector : "
         << gSuperblock.firstFreeSector
         << "\n\n";
}

//=========================================================
// Directory Helpers
//=========================================================

bool LoadCurrentDirectory(CFSDirectory& dir)
{
    return ReadSector(gCurrentDirectorySector, &dir);
}

bool SaveCurrentDirectory(const CFSDirectory& dir)
{
    return WriteSector(gCurrentDirectorySector, &dir);
}

int FindEntry(const CFSDirectory& dir, const std::string& name)
{
    for (int i = 0; i < CFS_DIRECTORY_ENTRIES; i++)
    {
        if (dir.entries[i].name[0] == '\0')
            continue;

        if (name == dir.entries[i].name)
            return i;
    }

    return -1;
}

//=========================================================
// pwd
//=========================================================

void PrintWorkingDirectory()
{
    cout << gCurrentPath << "\n";
}

//=========================================================
// ls
//=========================================================

void ListDirectory()
{
    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
    {
        cout << "Unable to read directory.\n";
        return;
    }

    cout << "\n";

    cout << left
         << setw(24) << "Name"
         << setw(10) << "Type"
         << setw(12) << "Size"
         << "\n";

    cout << string(46, '-') << "\n";

    int files = 0;
    int dirs = 0;

    for (int i = 0; i < CFS_DIRECTORY_ENTRIES; i++)
    {
        const auto& e = dir.entries[i];

        if (e.name[0] == '\0')
            continue;

        cout << left
             << setw(24);

        if (e.extension[0] != '\0')
            cout << (std::string(e.name) + "." + e.extension);
        else
            cout << e.name;

        if (e.attributes & CFS_DIRECTORY)
        {
            cout << setw(10) << "<DIR>";
            cout << setw(12) << "-";
            dirs++;
        }
        else
        {
            cout << setw(10) << "FILE";
            cout << setw(12) << e.fileSize;
            files++;
        }

        cout << "\n";
    }

    cout << "\n";

    cout << files << " file(s)\n";
    cout << dirs  << " dir(s)\n";
}

//=========================================================
// Help
//=========================================================

void PrintHelp()
{
    cout << "\n";

    cout << "Available commands\n";
    cout << "------------------\n";

    cout << "help      Show this help\n";
    cout << "info      Filesystem information\n";
    cout << "format    Format image\n";
    cout << "pwd       Print current directory\n";
    cout << "ls        List directory contents\n";
    cout << "cd        Change directory\n";
    cout << "mkdir     Create directory\n";
    cout << "add       Copy file into CFS\n";
    cout << "type      Display text file\n";
    cout << "edit      Edit a text file\n";
    cout << "del       Delete a file\n";
    cout << "exit      Exit shell\n";

    cout << "\n";
}

//=========================================================
// cd
//=========================================================

bool ChangeDirectory(const std::string& name)
{
    if (name == "..")
    {
        if (gCurrentPath == "\\")
            return true;

        // Remove trailing '\'
        if (!gCurrentPath.empty() &&
            gCurrentPath.back() == '\\')
        {
            gCurrentPath.pop_back();
        }

        size_t pos = gCurrentPath.find_last_of('\\');

        if (pos == std::string::npos || pos == 0)
        {
            gCurrentPath = "\\";
            gCurrentDirectorySector =
                CFS_ROOT_DIRECTORY_SECTOR;

            return true;
        }

        gCurrentPath =
            gCurrentPath.substr(0, pos);

        // Recalculate directory sector
        gCurrentDirectorySector =
            CFS_ROOT_DIRECTORY_SECTOR;

        CFSDirectory dir{};

        ReadSector(
            gCurrentDirectorySector,
            &dir
        );

        std::stringstream ss(
            gCurrentPath.substr(1));

        std::string token;

        while (getline(ss, token, '\\'))
        {
            if (token.empty())
                continue;

            int index =
                FindEntry(dir, token);

            if (index == -1)
                return false;

            gCurrentDirectorySector =
                dir.entries[index].firstSector;

            ReadSector(
                gCurrentDirectorySector,
                &dir
            );
        }

        return true;
    }

    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
        return false;

    int index =
        FindEntry(dir, name);

    if (index == -1)
    {
        cout << "Directory not found.\n";
        return false;
    }

    if (!(dir.entries[index].attributes &
          CFS_DIRECTORY))
    {
        cout << "Not a directory.\n";
        return false;
    }

    gCurrentDirectorySector =
        dir.entries[index].firstSector;

    if (gCurrentPath != "\\")
        gCurrentPath += "\\";

    gCurrentPath += name;

    return true;
}

//=========================================================
// mkdir
//=========================================================

bool MakeDirectory(const std::string& name)
{
    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
        return false;

    if (FindEntry(dir, name) != -1)
    {
        cout << "Directory already exists.\n";
        return false;
    }

    int freeEntry = -1;

    for (int i = 0;
         i < CFS_DIRECTORY_ENTRIES;
         i++)
    {
        if (dir.entries[i].name[0] == '\0')
        {
            freeEntry = i;
            break;
        }
    }

    if (freeEntry == -1)
    {
        cout << "Directory full.\n";
        return false;
    }

    uint32_t sector =
        gSuperblock.firstFreeSector++;

    SaveSuperblock();

    CFSDirectory empty{};

    WriteSector(
        sector,
        &empty
    );

    auto& e =
        dir.entries[freeEntry];

    memset(
        &e,
        0,
        sizeof(e));

    strncpy(
        e.name,
        name.c_str(),
        CFS_MAX_FILENAME - 1);

    e.attributes =
        CFS_DIRECTORY;

    e.firstSector =
        sector;

    SaveCurrentDirectory(dir);

    cout << "Directory created.\n";

    return true;
}
//=========================================================
// add
//=========================================================

bool AddFile(const std::string& hostFile)
{
    //-----------------------------------------------------
    // Open host file
    //-----------------------------------------------------

    ifstream file(hostFile, ios::binary);

    if (!file)
    {
        cout << "Unable to open host file.\n";
        return false;
    }

    file.seekg(0, ios::end);
    uint32_t fileSize =
        static_cast<uint32_t>(file.tellg());

    file.seekg(0, ios::beg);

    vector<char> buffer(fileSize);

    if (fileSize)
        file.read(buffer.data(), fileSize);

    file.close();

    //-----------------------------------------------------
    // Load current directory
    //-----------------------------------------------------

    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
    {
        cout << "Unable to read directory.\n";
        return false;
    }

    //-----------------------------------------------------
    // Find free directory entry
    //-----------------------------------------------------

    int freeEntry = -1;

    for (int i = 0;
         i < CFS_DIRECTORY_ENTRIES;
         i++)
    {
        if (dir.entries[i].name[0] == '\0')
        {
            freeEntry = i;
            break;
        }
    }

    if (freeEntry == -1)
    {
        cout << "Directory full.\n";
        return false;
    }

    //-----------------------------------------------------
    // Extract filename and extension
    //-----------------------------------------------------

    string filename = hostFile;

    size_t slash =
        filename.find_last_of("/\\");

    if (slash != string::npos)
        filename = filename.substr(slash + 1);

    string base;
    string ext;

    size_t dot =
        filename.find_last_of('.');

    if (dot != string::npos)
    {
        base = filename.substr(0, dot);
        ext  = filename.substr(dot + 1);
    }
    else
    {
        base = filename;
    }

    //-----------------------------------------------------
    // Reject duplicates
    //-----------------------------------------------------

    if (FindEntry(dir, base) != -1)
    {
        cout << "File already exists.\n";
        return false;
    }    
    //-----------------------------------------------------
    // Allocate sectors
    //-----------------------------------------------------

    uint32_t sectorsNeeded =
        (fileSize + CFS_SECTOR_SIZE - 1) /
        CFS_SECTOR_SIZE;

    if (sectorsNeeded == 0)
        sectorsNeeded = 1;

    uint32_t firstSector =
        gSuperblock.firstFreeSector;

    gSuperblock.firstFreeSector +=
        sectorsNeeded;

    SaveSuperblock();

    //-----------------------------------------------------
    // Write file data
    //-----------------------------------------------------

    for (uint32_t i = 0;
         i < sectorsNeeded;
         i++)
    {
        char sector[CFS_SECTOR_SIZE]{};

        uint32_t offset =
            i * CFS_SECTOR_SIZE;

        uint32_t remaining = 0;

        if (offset < fileSize)
            remaining = fileSize - offset;

        uint32_t bytes =
            remaining > CFS_SECTOR_SIZE
            ? CFS_SECTOR_SIZE
            : remaining;

        if (bytes)
        {
            memcpy(
                sector,
                buffer.data() + offset,
                bytes
            );
        }

        WriteSector(
            firstSector + i,
            sector
        );
    }

    //-----------------------------------------------------
    // Create directory entry
    //-----------------------------------------------------

    auto& e =
        dir.entries[freeEntry];

    memset(
        &e,
        0,
        sizeof(e));

    strncpy(
        e.name,
        base.c_str(),
        CFS_MAX_FILENAME - 1);

    strncpy(
        e.extension,
        ext.c_str(),
        CFS_MAX_EXTENSION - 1);

    e.attributes =
        CFS_FILE;

    e.firstSector =
        firstSector;

    e.sectorCount =
        sectorsNeeded;

    e.fileSize =
        fileSize;

    //-----------------------------------------------------
    // Save directory
    //-----------------------------------------------------

    SaveCurrentDirectory(dir);

    cout << "File added successfully.\n";

    return true;
}

//=========================================================
// type
//=========================================================

bool TypeFile(const std::string& name)
{
    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
    {
        cout << "Unable to read directory.\n";
        return false;
    }

    string base = name;
    string ext;

    size_t dot = base.find_last_of('.');

    if (dot != string::npos)
    {
        ext = base.substr(dot + 1);
        base = base.substr(0, dot);
    }

    int index = -1;

    for (int i = 0; i < CFS_DIRECTORY_ENTRIES; i++)
    {
        auto& e = dir.entries[i];

        if (e.name[0] == '\0')
            continue;

        if (strcmp(e.name, base.c_str()) != 0)
            continue;

        if (ext.empty() ||
            strcmp(e.extension, ext.c_str()) == 0)
        {
            index = i;
            break;
        }
    }

    if (index == -1)
    {
        cout << "File not found.\n";
        return false;
    }

    auto& e = dir.entries[index];

    if (e.attributes & CFS_DIRECTORY)
    {
        cout << "Cannot type a directory.\n";
        return false;
    }

    vector<char> buffer(e.fileSize);

    uint32_t remaining = e.fileSize;
    uint32_t offset = 0;

    for (uint32_t s = 0;
         s < e.sectorCount;
         s++)
    {
        char sector[CFS_SECTOR_SIZE];

        if (!ReadSector(
                e.firstSector + s,
                sector))
        {
            cout << "Read error.\n";
            return false;
        }

        uint32_t bytes =
            remaining > CFS_SECTOR_SIZE
            ? CFS_SECTOR_SIZE
            : remaining;

        memcpy(
            buffer.data() + offset,
            sector,
            bytes);

        offset += bytes;
        remaining -= bytes;
    }

    cout << "\n";

    if (!buffer.empty())
    {
        cout.write(
            buffer.data(),
            buffer.size());
    }

    cout << "\n";

    return true;
}

//=========================================================
// del
//=========================================================

bool DeleteFile(const std::string& name)
{
    CFSDirectory dir{};

    if (!LoadCurrentDirectory(dir))
    {
        cout << "Unable to read directory.\n";
        return false;
    }

    string base = name;
    string ext;

    size_t dot = base.find_last_of('.');

    if (dot != string::npos)
    {
        ext = base.substr(dot + 1);
        base = base.substr(0, dot);
    }

    int index = -1;

    for (int i = 0; i < CFS_DIRECTORY_ENTRIES; i++)
    {
        auto& e = dir.entries[i];

        if (e.name[0] == '\0')
            continue;

        if (strcmp(e.name, base.c_str()) != 0)
            continue;

        if (ext.empty() ||
            strcmp(e.extension, ext.c_str()) == 0)
        {
            index = i;
            break;
        }
    }

    if (index == -1)
    {
        cout << "File not found.\n";
        return false;
    }

    if (dir.entries[index].attributes & CFS_DIRECTORY)
    {
        cout << "Use rmdir for directories.\n";
        return false;
    }

    memset(
        &dir.entries[index],
        0,
        sizeof(CFSDirectoryEntry));

    SaveCurrentDirectory(dir);

    cout << "File deleted.\n";

    return true;
}

//=========================================================
// edit
//=========================================================

bool EditFile(const std::string& name)
{
    cout << "\n";
    cout << "Cataclysm Micro Editor\n";
    cout << "----------------------\n";
    cout << "Enter text below.\n";
    cout << "Type :wq on its own line to save.\n";
    cout << "Type :q to cancel.\n\n";

    std::vector<std::string> lines;

    std::string line;

    while (true)
    {
        std::getline(cin, line);

        if (line == ":q")
        {
            cout << "Edit cancelled.\n";
            return false;
        }

        if (line == ":wq")
            break;

        lines.push_back(line);
    }

    //-----------------------------------------------------
    // Build file buffer
    //-----------------------------------------------------

    std::string text;

    for (size_t i = 0; i < lines.size(); i++)
    {
        text += lines[i];

        if (i + 1 != lines.size())
            text += '\n';
    }

    //-----------------------------------------------------
    // Delete old copy if it exists
    //-----------------------------------------------------

    DeleteFile(name);

    //-----------------------------------------------------
    // Create temporary host file
    //-----------------------------------------------------

    std::string tempName = name;

    std::ofstream temp(
        tempName,
        std::ios::binary);

    if (!temp)
    {
        cout << "Unable to create temporary file.\n";
        return false;
    }

    temp.write(
        text.data(),
        text.size());

    temp.close();

    //-----------------------------------------------------
    // Replace file in CFS
    //-----------------------------------------------------

    if (!AddFile(tempName))
    {
        remove(tempName.c_str());

        cout << "Unable to save file.\n";
        return false;
    }

    remove(tempName.c_str());

    cout << "Saved.\n";

    return true;
}
//=========================================================
// Shell
//=========================================================

void RunShell(bool scriptMode, const string& scriptFile)
{
    cout << "\n";
    cout << "Cataclysm OS Disk Services Shell\n";
    cout << "--------------------------------\n";
    cout << "Type 'help' for a list of commands.\n\n";

    istream* input = &cin;
    ifstream script;

    if (scriptMode)
    {
        script.open(scriptFile);

        if (!script)
        {
            cout << "Unable to open script file.\n";
            return;
        }

        input = &script;
    }

    string line;

    while (true)
    {
        if (!scriptMode)
            PrintPrompt();

        if (!getline(*input, line))
            break;

        //-------------------------------------------------
        // Remove ;; comments
        //-------------------------------------------------

        size_t comment = line.find(";;");

        if (comment != string::npos)
            line.erase(comment);

        //-------------------------------------------------
        // Trim whitespace
        //-------------------------------------------------

        while (!line.empty() &&
               (line.back() == ' ' || line.back() == '\t'))
            line.pop_back();

        size_t first = line.find_first_not_of(" \t");

        if (first == string::npos)
            continue;

        line.erase(0, first);

        //-------------------------------------------------
        // Echo script command
        //-------------------------------------------------

        if (scriptMode)
        {
            PrintPrompt();
            cout << line << "\n";
        }

        stringstream ss(line);

        string command;
        ss >> command;

        //-------------------------------------------------
        // help
        //-------------------------------------------------

        if (command == "help")
        {
            PrintHelp();
        }

        //-------------------------------------------------
        // info
        //-------------------------------------------------

        else if (command == "info")
        {
            PrintInfo();
        }

        //-------------------------------------------------
        // pwd
        //-------------------------------------------------

        else if (command == "pwd")
        {
            PrintWorkingDirectory();
        }

        //-------------------------------------------------
        // ls
        //-------------------------------------------------

        else if (command == "ls")
        {
            ListDirectory();
        }

        //-------------------------------------------------
        // cd
        //-------------------------------------------------

        else if (command == "cd")
        {
            string dir;
            ss >> dir;

            if (dir.empty())
                cout << "Usage: cd <directory>\n";
            else
                ChangeDirectory(dir);
        }

        //-------------------------------------------------
        // mkdir
        //-------------------------------------------------

        else if (command == "mkdir")
        {
            string dir;
            ss >> dir;

            if (dir.empty())
                cout << "Usage: mkdir <directory>\n";
            else
                MakeDirectory(dir);
        }

        //-------------------------------------------------
        // add
        //-------------------------------------------------

        else if (command == "add")
        {
            string file;
            ss >> file;

            if (file.empty())
                cout << "Usage: add <host-file>\n";
            else
                AddFile(file);
        }

        //-------------------------------------------------
        // type
        //-------------------------------------------------

        else if (command == "type")
        {
            string file;
            ss >> file;

            if (file.empty())
                cout << "Usage: type <file>\n";
            else
                TypeFile(file);
        }

        //-------------------------------------------------
        // del
        //-------------------------------------------------

        else if (command == "del")
        {
            string file;
            ss >> file;

            if (file.empty())
                cout << "Usage: del <file>\n";
            else
                DeleteFile(file);
        }

        //-------------------------------------------------
        // edit
        //-------------------------------------------------

        else if (command == "edit")
        {
            string file;
            ss >> file;

            if (file.empty())
            {
                cout << "Usage: edit <file>\n";
            }
            else
            {
                EditFile(file);
            }
        }

        //-------------------------------------------------
        // format
        //-------------------------------------------------

        else if (command == "format")
        {
            if (scriptMode)
            {
                FormatImage();
            }
            else
            {
                cout << "WARNING: This will erase the image.\n";
                cout << "Continue? (y/n): ";

                string answer;
                getline(cin, answer);

                if (answer == "y" || answer == "Y")
                    FormatImage();
            }
        }

        //-------------------------------------------------
        // exit
        //-------------------------------------------------

        else if (command == "exit")
        {
            break;
        }

        //-------------------------------------------------
        // Unknown
        //-------------------------------------------------

        else
        {
            cout << "Unknown command. Type 'help'.\n";
        }
    }
}

void InitShell() {
    //-----------------------------------------------------
    // Detect filesystem
    //-----------------------------------------------------

    bool formatted = LoadSuperblock();

    if (!formatted)
    {
        cout << "Warning - Image not formatted.\n";
        cout << "Type 'format' to create a CFS filesystem.\n\n";

        memset(&gSuperblock, 0, sizeof(gSuperblock));

        gCurrentDirectorySector =
            CFS_ROOT_DIRECTORY_SECTOR;

        gCurrentPath = "\\";
    }
    else
    {
        gCurrentDirectorySector =
            gSuperblock.rootDirectorySector;

        gCurrentPath = "\\";
    }
}

void ScriptMode(const string& scriptFile)
{
    InitShell();

    //-----------------------------------------------------
    // Run script
    //-----------------------------------------------------

    RunShell(true, scriptFile);

    //-----------------------------------------------------
    // Cleanup
    //-----------------------------------------------------

    CloseImage();

    cout << "\nScript complete.\n";
}

void InteractiveMode() {
    InitShell();

    //-----------------------------------------------------
    // Start shell
    //-----------------------------------------------------

    RunShell(false, "");

    //-----------------------------------------------------
    // Cleanup
    //-----------------------------------------------------

    CloseImage();

    cout << "\nGoodbye.\n";

}

//=========================================================
// main
//=========================================================

int main(int argc, char* argv[])
{
    cout << "Cataclysm OS Disk Services Shell\n";
    cout << "================================\n\n";

    //-----------------------------------------------------
    // Check arguments
    //-----------------------------------------------------

    if (argc != 2 && argc != 4)
    {
        cout << "Usage:\n";
        cout << "    catadiskshell <image>\n";
        cout << "    catadiskshell <image> -s <script>\n";
        return 1;
    }

    //-----------------------------------------------------
    // Open image
    //-----------------------------------------------------

    if (!OpenImage(argv[1]))
    {
        cout << "Unable to open image.\n";
        return 1;
    }

    //-----------------------------------------------------
    // Interactive mode
    //-----------------------------------------------------

    if (argc == 2)
    {
        InteractiveMode();
        return 0;
    }

    //-----------------------------------------------------
    // Script mode
    //-----------------------------------------------------

    if (string(argv[2]) == "-s")
    {
        ScriptMode(argv[3]);
        return 0;
    }

    //-----------------------------------------------------
    // Invalid option
    //-----------------------------------------------------

    cout << "Unknown option '" << argv[2] << "'\n";
    cout << "Usage:\n";
    cout << "    catadiskshell <image>\n";
    cout << "    catadiskshell <image> -s <script>\n";

    CloseImage();
    return 1;
}