#include "userprog/syscall.h"
#include <stdio.h>
#include <syscall-nr.h>
#include "threads/interrupt.h"
#include "threads/thread.h"
#include "threads/vaddr.h"
#include "userprog/pagedir.h"
#include "userprog/process.h"
#include "filesys/filesys.h"
#include "filesys/file.h"
#include "devices/shutdown.h"
#include "devices/input.h"

static void syscall_handler (struct intr_frame *);
struct lock filesys_lock;

/* Pointer doğrulama */
static void
validate_ptr (const void *ptr)
{
  if (ptr == NULL || !is_user_vaddr (ptr) ||
      pagedir_get_page (thread_current ()->pagedir, ptr) == NULL)
    {
      thread_current ()->exit_status = -1;
      thread_exit ();
    }
}

static void
validate_str (const char *str)
{
  validate_ptr (str);
  validate_ptr ((char *) str + 3);
  while (*str != '\0')
    {
      str++;
      validate_ptr (str);
    }
}

static void
validate_buf (const void *buf, unsigned size)
{
  const char *p = buf;
  unsigned i;
  for (i = 0; i < size; i++)
    validate_ptr (p + i);
}

static int
get_arg (struct intr_frame *f, int offset)
{
  int *ptr = (int *) f->esp + offset;
  validate_ptr (ptr);
  validate_ptr ((char *) ptr + 3);
  return *ptr;
}

/* fd'den file pointer'ı al */
static struct file *
get_file (int fd)
{
  struct thread *t = thread_current ();
  if (fd < 2 || fd >= 32 || t->fd_table[fd] == NULL)
    return NULL;
  return t->fd_table[fd];
}

static void
syscall_exit (int status)
{
  thread_current ()->exit_status = status;
  thread_exit ();
}

void
syscall_init (void)
{
  lock_init (&filesys_lock);
  intr_register_int (0x30, 3, INTR_ON, syscall_handler, "syscall");
}

static void
syscall_handler (struct intr_frame *f)
{
  validate_ptr (f->esp);
  validate_ptr ((char *) f->esp + 3);
  int syscall_num = *(int *) f->esp;

  switch (syscall_num)
    {
    case SYS_HALT:
      shutdown_power_off ();
      break;

    case SYS_EXIT:
      syscall_exit (get_arg (f, 1));
      break;

    case SYS_EXEC:
      {
        const char *cmd = (const char *) get_arg (f, 1);
        validate_str (cmd);
        tid_t tid = process_execute (cmd);
        if (tid == TID_ERROR)
          f->eax = -1;
        else
          {
            struct thread *child = NULL;
            struct list_elem *e;
            struct thread *cur = thread_current ();
            for (e = list_begin (&cur->children);
                 e != list_end (&cur->children);
                 e = list_next (e))
              {
                struct thread *t = list_entry (e, struct thread, child_elem);
                if (t->tid == tid)
                  {
                    child = t;
                    break;
                  }
              }
            if (child != NULL)
              {
                sema_down (&child->load_sema);
                f->eax = child->load_success ? tid : -1;
              }
            else
              f->eax = -1;
          }
      }
      break;

    case SYS_WAIT:
      f->eax = process_wait (get_arg (f, 1));
      break;

    case SYS_CREATE:
      {
        const char *name = (const char *) get_arg (f, 1);
        unsigned size = (unsigned) get_arg (f, 2);
        validate_str (name);
        lock_acquire (&filesys_lock);
        f->eax = filesys_create (name, size);
        lock_release (&filesys_lock);
      }
      break;

    case SYS_REMOVE:
      {
        const char *name = (const char *) get_arg (f, 1);
        validate_str (name);
        lock_acquire (&filesys_lock);
        f->eax = filesys_remove (name);
        lock_release (&filesys_lock);
      }
      break;

    case SYS_OPEN:
      {
        const char *name = (const char *) get_arg (f, 1);
        validate_str (name);
        lock_acquire (&filesys_lock);
        struct file *file = filesys_open (name);
        lock_release (&filesys_lock);
        if (file == NULL)
          {
            f->eax = -1;
            break;
          }
        struct thread *t = thread_current ();
        if (t->next_fd >= 32)
          {
            file_close (file);
            f->eax = -1;
            break;
          }
        t->fd_table[t->next_fd] = file;
        f->eax = t->next_fd++;
      }
      break;

    case SYS_FILESIZE:
      {
        int fd = get_arg (f, 1);
        struct file *file = get_file (fd);
        if (file == NULL) { f->eax = -1; break; }
        lock_acquire (&filesys_lock);
        f->eax = file_length (file);
        lock_release (&filesys_lock);
      }
      break;

    case SYS_READ:
      {
        int fd = get_arg (f, 1);
        void *buffer = (void *) get_arg (f, 2);
        unsigned size = (unsigned) get_arg (f, 3);
        validate_buf (buffer, size);
        if (fd == 0)
          {
            unsigned i;
            char *buf = buffer;
            for (i = 0; i < size; i++)
              buf[i] = input_getc ();
            f->eax = size;
          }
        else
          {
            struct file *file = get_file (fd);
            if (file == NULL) { f->eax = -1; break; }
            lock_acquire (&filesys_lock);
            f->eax = file_read (file, buffer, size);
            lock_release (&filesys_lock);
          }
      }
      break;

    case SYS_WRITE:
      {
        int fd = get_arg (f, 1);
        const void *buffer = (const void *) get_arg (f, 2);
        unsigned size = (unsigned) get_arg (f, 3);
        validate_buf (buffer, size);
        if (fd == 1)
          {
            putbuf (buffer, size);
            f->eax = size;
          }
        else
          {
            struct file *file = get_file (fd);
            if (file == NULL) { f->eax = -1; break; }
            lock_acquire (&filesys_lock);
            f->eax = file_write (file, buffer, size);
            lock_release (&filesys_lock);
          }
      }
      break;

    case SYS_SEEK:
      {
        int fd = get_arg (f, 1);
        unsigned pos = (unsigned) get_arg (f, 2);
        struct file *file = get_file (fd);
        if (file == NULL) break;
        lock_acquire (&filesys_lock);
        file_seek (file, pos);
        lock_release (&filesys_lock);
      }
      break;

    case SYS_TELL:
      {
        int fd = get_arg (f, 1);
        struct file *file = get_file (fd);
        if (file == NULL) { f->eax = -1; break; }
        lock_acquire (&filesys_lock);
        f->eax = file_tell (file);
        lock_release (&filesys_lock);
      }
      break;

    case SYS_CLOSE:
      {
        int fd = get_arg (f, 1);
        struct file *file = get_file (fd);
        if (file == NULL) { syscall_exit (-1); break; }
        lock_acquire (&filesys_lock);
        file_close (file);
        lock_release (&filesys_lock);
        thread_current ()->fd_table[fd] = NULL;
      }
      break;

    default:
      syscall_exit (-1);
      break;
    }
}