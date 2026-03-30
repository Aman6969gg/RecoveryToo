#include <QCoreApplication>

#include <QFile>
#include <QTextStream>
#include <QStorageInfo>
#include <QTextStreamManipulator>
// #include <iomanip>

void Memory_Scan(QTextStream &out, QTextStream &input);
int File_manage(QString &name_of_file,QTextStream &out, QTextStream &input);
QString Get_Raw_Disk(QString partition);
int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);


    QTextStream input(stdin);
    QTextStream out(stdout);
    QString name_of_file;

    Memory_Scan(out,input);
    // File_manage(name_of_file);

    return 0;

}


void Memory_Scan(QTextStream &out,QTextStream &input){
    QList<QStorageInfo> Partitions = QStorageInfo::mountedVolumes();
    out<<" this is a branch main2 number of partition that are present are "<<Partitions.size();
    out.flush();
    for(int i = 0;i<Partitions.size();i++)
    {
        QStorageInfo drive = Partitions[i];
        // if(!drive.device().startsWith("/dev/"))
        {
        if(drive.fileSystemType() != "tmpfs")
            {
            out<<"\nThis is the " <<i<<" drive partition  ";
            out<<"\nDevice: " <<QString(drive.device());
            out<<"\nRootPath: "<<drive.rootPath();
            out<<"\nFileSystem:"<<drive.fileSystemType();
            out<<"\nName: "<< drive.name();
            out<<"\nSize: "<<drive.bytesTotal()/(1024*1024)<<" MB"; // converted into mb
            out<<"\n-----------------------------\n\n\n";
            out.flush();
            }
        }

    }

    int choice;
    out<<"\nSelect partition index: ";
    out.flush();
    QString input_Choice = input.readLine();
    choice = input_Choice.toInt();
    QStorageInfo selected = Partitions[choice];
    QString partition = selected.device();
    // QString rawDisk = Get_Raw_Disk(partition);


    out<<"\nselecte: "<<partition;
    out.flush();
    // out<<"\nRaw Disk: " << rawDisk;
    out.flush();

    QFile disk(partition);
    if(!disk.open(QIODevice::ReadOnly)){
        out<< "\nfailed to open the disk";
        return ;
    }
    out<<"\ndisk open successfully\n";

    const int chunkSize = 4096;
    qint64 position = 0;
    out<<disk.atEnd();
    out<<"\nopen status "<<disk.isOpen();
    out<<"\ndisk size "<<disk.size();
    while(true){
        // out<<"disk is being run";
        out.flush();
        QByteArray chunk = disk.read(chunkSize);
        if(chunk.isEmpty())break;
        for(int i = 0;i<chunk.size()-2;i++){
            if((unsigned char)chunk[i]== 0xFF &&
                (unsigned char)chunk[i+1] == 0xD8 &&
                (unsigned char)chunk[i+2]== 0xFF){
                out<<"jpeg found at byte : "<< position+i;
                out.flush();
                // disk.seek(position+1);
                // QString name_of_file = QString::number(position+1);
                // File_manage(name_of_file,out,input);SR
                while(true){
                    int j = i;

                    if((unsigned char)chunk[j]==0xFF &&
                        (unsigned char )chunk[j+1]==0xD9){
                        out<<"found FF and D9 at this position "<<position+1;
                        break;


                    }
                      j++;
                }


            }




        }
        position +=chunk.size();
    }

}

int File_manage(QString &name_of_file, QTextStream &out, QTextStream &input ){
    out<<"enter the file name is \n"<<&name_of_file;
    out.flush();
    QString jpeg =".jpeg";

    QString filename = name_of_file+jpeg;
    QFile file(filename);
    out<<"["<<filename<<"]";
    out.flush();

    if(file.exists())
    {

        if(file.open(QIODevice::ReadOnly)){
            out <<"file opend successfully\n";
            out.flush();
        }
    }
    else{
        out<<"file failed to open or it doesnt exists \n";
        out.flush();
        out<<"do u want to create a new file enter 1 or end the task with 0 \n";
        out.flush();
        QString choice = input.readLine();
        int bit = choice.toInt();
        if(bit == 1){
            if(file.open(QIODevice::WriteOnly)){
                out<<"file is created now\n";
                out.flush();
            }
        }
        else{
            out<<"terminated\n";
            out.flush();
        }
    }
    return 0;
}
