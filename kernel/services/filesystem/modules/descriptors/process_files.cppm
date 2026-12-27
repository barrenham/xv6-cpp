module;
#include "kernel/io/filesystem_types.h"
export module xv.fs:process_files;
export import :file;
export import :descriptor_table;

export namespace xv::fs
{

ProcessFiles *create_process_files();
void destroy_process_files(ProcessFiles *);
bool inherit_process_files(ProcessFiles &, const ProcessFiles &);
void close_process_files(ProcessFiles &);
void close_exec_files(ProcessFiles &);
int inspect_process_files(const ProcessFiles &, DescriptorVisitor, void *);
FilePins *create_fd_pins();
void destroy_fd_pins(FilePins *);
File *pin_fd(ProcessFiles &, FilePins &, int);
void clear_fd_pins(FilePins &);
File *retain_fd(const ProcessFiles &, int);
int install_fd(ProcessFiles &, File *, unsigned, int, unsigned long *);
File *take_fd(ProcessFiles &, int, unsigned long);
bool close_fd(ProcessFiles &, int, unsigned long);
int duplicate_fd(ProcessFiles &, int);
int get_fd_flags(const ProcessFiles &, int);
int set_fd_flags(ProcessFiles &, int, unsigned);
Inode *retain_working_directory(const ProcessFiles &);
void set_working_directory(ProcessFiles &, Inode *);
}
