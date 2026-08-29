# Создание виртуальной файловой системы (VFS)

## Условие

Создать виртуальную файловую систему с минимальным набором действий для
регистрации и монтирования собственной файловой системы. Дополнительно
организовать slab-кэш для inode.

## Структура модуля

У файловой системы 4 точки входа:

- `init` — регистрация ФС, создание slab-кэша;
- `exit` — освобождение кэша, дерегистрация ФС;
- `mount` — монтирование (через `mount_nodev`, без блочного устройства);
- `kill_sb` — размонтирование (`kill_litter_super`).

Регистрация выполняется функцией `register_filesystem(&myvfs_type)`. В структуре
`struct file_system_type` заполняются поля `name`, `owner`, `mount`, `kill_sb`.

При монтировании вызывается `myvfs_fill_sb`, которая инициализирует суперблок
(размер блока, магическое число, операции суперблока), создаёт корневой inode
функцией `myvfs_make_inode` и корневой каталог через `d_make_root`. Файловые и
inode-операции берутся из libfs: `simple_dir_operations`,
`simple_dir_inode_operations`, `simple_statfs`, `generic_delete_inode`.

Slab-кэш создаётся в `myvfs_init` через `kmem_cache_create` и уничтожается в
`myvfs_exit` через `kmem_cache_destroy`. Он позволяет повторно использовать уже
инициализированные объекты inode без повторной инициализации.

## Сборка

```bash
make          # сборка модуля
make clean    # очистка
```

## Запуск

Вместо реального диска используется loop-устройство — драйвер "диска", который
пишет данные не на физическое устройство, а в файл (образ диска).

```bash
sudo insmod myvfs.ko          # загрузка модуля
cat /proc/filesystems | grep myvfs

touch image                   # образ диска
mkdir directory               # точка монтирования

sudo mount -o loop -t myvfs ./image ./directory
mount | grep myvfs
cat /proc/mounts | grep myvfs
ls -ail ./directory

dmesg | tail -20              # сообщения от модуля

sudo umount ./directory       # размонтирование
sudo rmmod myvfs              # выгрузка модуля

rm -rf directory image
```

Информацию о slab-кэше можно посмотреть так:

```bash
cat /proc/slabinfo | grep myvfs
```

## Примечания

- `simple_statfs` — заглушка libfs, возвращающая статистику ФС.
- `generic_delete_inode` — заглушка libfs для удаления inode, когда на него не
  осталось ссылок.
- В `/proc/filesystems` отсутствие пометки `nodev` означает, что для
  монтирования требуется блочное устройство; здесь ФС монтируется без него.
