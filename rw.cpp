#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <fstream>
#include <chrono>
#include <cstdlib>
#include <algorithm>

using namespace std;

mutex mtx;
condition_variable canRead;
condition_variable canWrite;

int readersOnFile[3] = {0,0,0};
int activeReaders = 0;

bool writerActive = false;
bool writerWaiting = false;

string files[3] = {"Initial", "Initial", "Initial"};

void logStatus(string action)
{
    ofstream log("log.txt", ios::app);

    log << "ACTION: " << action << endl;

    log << "Readers on files: ";
    log << "File1=" << readersOnFile[0] << " ";
    log << "File2=" << readersOnFile[1] << " ";
    log << "File3=" << readersOnFile[2] << endl;

    log << "Writer active: " << (writerActive ? "YES" : "NO") << endl;

    log << "File contents: ";
    log << files[0] << " | " << files[1] << " | " << files[2] << endl;

    log << "---------------------------" << endl;

    log.close();
}

int chooseFile()
{
    int index = 0;

    for(int i=1;i<3;i++)
    {
        if(readersOnFile[i] < readersOnFile[index])
            index = i;
    }

    return index;
}

void reader(int id)
{
    unique_lock<mutex> lock(mtx);

    while(writerActive || writerWaiting)
        canRead.wait(lock);

    activeReaders++;

    int fileIndex = chooseFile();
    readersOnFile[fileIndex]++;

    string content = files[fileIndex];

    logStatus("Reader " + to_string(id) + " started reading file " + to_string(fileIndex));

    lock.unlock();

    cout << "Reader " << id << " reading from replica " << fileIndex+1 << endl;

    this_thread::sleep_for(chrono::milliseconds(rand()%500 + 200));

    lock.lock();

    readersOnFile[fileIndex]--;
    activeReaders--;

    logStatus("Reader " + to_string(id) + " finished reading");

    if(activeReaders == 0)
        canWrite.notify_one();

    lock.unlock();
}

void writer()
{
    while(true)
    {
        this_thread::sleep_for(chrono::milliseconds(rand()%2000 + 1000));

        unique_lock<mutex> lock(mtx);

        writerWaiting = true;

        while(activeReaders > 0 || writerActive)
            canWrite.wait(lock);

        writerWaiting = false;
        writerActive = true;

        logStatus("Writer started writing");

        lock.unlock();

        string newContent = "Update_" + to_string(rand()%1000);

        for(int i=0;i<3;i++)
            files[i] = newContent;

        cout << "Writer updated all replicas: " << newContent << endl;

        this_thread::sleep_for(chrono::milliseconds(800));

        lock.lock();

        writerActive = false;

        logStatus("Writer finished writing");

        canRead.notify_all();
        canWrite.notify_one();

        lock.unlock();
    }
}

int main()
{
    srand(time(NULL));

    thread w(writer);

    vector<thread> readers;

    for(int i=1;i<=20;i++)
    {
        this_thread::sleep_for(chrono::milliseconds(rand()%800 + 200));
        readers.push_back(thread(reader,i));
    }

    for(auto &t : readers)
        t.join();

    w.join();

    return 0;
}
