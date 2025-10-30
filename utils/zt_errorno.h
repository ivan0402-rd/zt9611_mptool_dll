/* SPDX-License-Identifier: GPL-2.0-or-later */
/**
 *
 *
 * error number
 *
 * Copyright (C) 2023-2023
 *
 */

#ifndef __ZT_ERRORNO_H__
#define __ZT_ERRORNO_H__

#ifdef    __cplusplus
extern "C" {
#endif

/*
 * Error codes
 */

#define ERR_PERM            1 /* Not super-user */
#define ERR_NOENT           2 /* No such file or directory */
#define ERR_SRCH            3 /* No such process */
#define ERR_INTR            4 /* interrupted system call */
#define ERR_IO              5 /* I/O error */
#define ERR_NXIO            6 /* No such device or address */
#define ERR_2BIG            7 /* Arg list too long */
#define ERR_NOEXEC          8 /* Exec format error */
#define ERR_BADF            9 /* Bad file number */
#define ERR_CHILD           10 /* No children */
#define ERR_AGAIN           11 /* Resource temporarily unavailable */
#define ERR_NOMEM           12 /* Not enough core */
#define ERR_ACCES           13 /* Permission denied */
#define ERR_FAULT           14 /* Bad address */
#define ERR_NOTBLK          15 /* Block device required */
#define ERR_BUSY            16 /* Mount device busy */
#define ERR_EXIST           17 /* File exists */
#define ERR_XDEV            18 /* Cross-device link */
#define ERR_NODEV           19 /* No such device */
#define ERR_NOTDIR          20 /* Not a directory */
#define ERR_ISDIR           21 /* Is a directory */
#define ERR_INVAL           22 /* Invalid argument */
#define ERR_NFILE           23 /* File table overflow */
#define ERR_MFILE           24 /* Too many open files */
#define ERR_NOTTY           25 /* Inappropriate ioctl for device */
#define ERR_TXTBSY          26 /* Text file busy */
#define ERR_FBIG            27 /* File too large */
#define ERR_NOSPC           28 /* No space left on device */
#define ERR_SPIPE           29 /* Illegal seek */
#define ERR_ROFS            30 /* Read only file system */
#define ERR_MLINK           31 /* Too many links */
#define ERR_PIPE            32 /* Broken pipe */
#define ERR_DOM             33 /* Math arg out of domain of func */
#define ERR_RANGE           34 /* Math result not representable */
#define ERR_NOMSG           35 /* No message of desired type */
#define ERR_IDRM            36 /* Identifier removed */
#define ERR_CHRNG           37 /* Channel number out of range */
#define ERR_L2NSYNC         38 /* Level 2 not synchronized */
#define ERR_L3HLT           39 /* Level 3 halted */
#define ERR_L3RST           40 /* Level 3 reset */
#define ERR_LNRNG           41 /* Link number out of range */
#define ERR_UNATCH          42 /* Protocol driver not attached */
#define ERR_NOCSI           43 /* No CSI structure available */
#define ERR_L2HLT           44 /* Level 2 halted */
#define ERR_DEADLK          45 /* Deadlock condition. */
#define ERR_NOLCK           46 /* No record locks available. */
#define ERR_CANCELED        47 /* Operation canceled */
#define ERR_NOTSUP          48 /* Operation not supported */

/* Filesystem Quotas */
#define ERR_DQUOT           49 /* Disc quota exceeded */

/* Convergent Error Returns */
#define ERR_BADE            50 /* invalid exchange */
#define ERR_BADR            51 /* invalid request descriptor */
#define ERR_XFULL           52 /* exchange full */
#define ERR_NOANO           53 /* no anode  */
#define ERR_BADRQC          54 /* invalid request code */
#define ERR_BADSLT          55 /* invalid slot  */
#define ERR_DEADLOCK        56 /* file locking deadlock error */

#define ERR_BFONT           57 /* bad font file fmt */

/* stream problems */
#define ERR_NOSTR           60 /* Device not a stream */
#define ERR_NODATA          61 /* no data (for no delay io) */
#define ERR_TIME            62 /* timer expired */
#define ERR_NOSR            63 /* out of streams resources */

#define ERR_NONET           64 /* Machine is not on the network */
#define ERR_NOPKG           65 /* Package not installed */
#define ERR_REMOTE          66 /* The object is remote */
#define ERR_NOLINK          67 /* the link has been severed */
#define ERR_ADV             68 /* advertise error */
#define ERR_SRMNT           69 /* srmount error */

#define ERR_COMM            70 /* Communication error on send */
#define ERR_PROTO           71 /* Protocol error */
#define ERR_MULTIHOP        74 /* multihop attempted */
#define ERR_BADMSG          77 /* trying to read unreadable message */
#define ERR_NAMETOOLONG     78 /* path name is too long */
#define ERR_OVERFLOW        79 /* value too large to be stored in data type */
#define ERR_NOTUNIQ         80 /* given log. name not unique */
#define ERR_BADFD           81 /* f.d. invalid for this operation */
#define ERR_REMCHG          82 /* Remote address changed */

/* shared library problems */
#define ERR_LIBACC          83 /* Can't access a needed shared lib. */
#define ERR_LIBBAD          84 /* Accessing a corrupted shared lib. */
#define ERR_LIBSCN          85 /* .lib section in a.out corrupted. */
#define ERR_LIBMAX          86 /* Attempting to link in too many libs. */
#define ERR_LIBEXEC         87 /* Attempting to exec a shared library. */
#define ERR_ILSEQ           88 /* Illegal byte sequence. */
#define ERR_NOSYS           89 /* Unsupported file system operation */
#define ERR_LOOP            90 /* Symbolic link loop */
#define ERR_RESTART         91 /* Restartable system call */
#define ERR_STRPIPE         92 /* if pipe/FIFO, don't sleep in stream head */
#define ERR_NOTEMPTY        93 /* directory not empty */
#define ERR_USERS           94 /* Too many users (for UFS) */

/* BSD Networking Software */
/* argument errors */
#define ERR_NOTSOCK         95 /* Socket operation on non-socket */
#define ERR_DESTADDRREQ     96 /* Destination address required */
#define ERR_MSGSIZE         97 /* Message too long */
#define ERR_PROTOTYPE       98 /* Protocol wrong type for socket */
#define ERR_NOPROTOOPT      99 /* Protocol not available */
#define ERR_PROTONOSUPPORT  120 /* Protocol not supported */
#define ERR_SOCKTNOSUPPORT  121 /* Socket type not supported */
#define ERR_OPNOTSUPP       122 /* Operation not supported on socket */
#define ERR_PFNOSUPPORT     123 /* Protocol family not supported */
#define ERR_AFNOSUPPORT     124 /* Address family not supported by */
/* protocol family */
#define ERR_ADDRINUSE       125 /* Address already in use */
#define ERR_ADDRNOTAVAIL    126 /* Can't assign requested address */
/* operational errors */
#define ERR_NETDOWN         127 /* Network is down */
#define ERR_NETUNREACH      128 /* Network is unreachable */
#define ERR_NETRESET        129 /* Network dropped connection because */
/* of reset */
#define ERR_CONNABORTED     130 /* Software caused connection abort */
#define ERR_CONNRESET       131 /* Connection reset by peer */
#define ERR_NOBUFS          132 /* No buffer space available */
#define ERR_ISCONN          133 /* Socket is already connected */
#define ERR_NOTCONN         134 /* Socket is not connected */
/* XENIX has 135 - 142 */
#define ERR_SHUTDOWN        143 /* Can't send after socket shutdown */
#define ERR_TOOMANYREFS     144 /* Too many references: can't splice */
#define ERR_TIMEDOUT        145 /* Connection timed out */
#define ERR_CONNREFUSED     146 /* Connection refused */
#define ERR_HOSTDOWN        147 /* Host is down */
#define ERR_HOSTUNREACH     148 /* No route to host */
#define ERR_WOULDBLOCK      ERR_AGAIN
#define ERR_ALREADY         149 /* operation already in progress */
#define ERR_INPROGRESS      150 /* operation now in progress */

/* SUN Network File System */
#define ERR_STALE           151 /* Stale NFS file handle */

#ifdef __cplusplus
}
#endif

#endif /* __ERRORNO_H__ */