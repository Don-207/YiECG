# YiECG Bootloader

Function: reserve a separately buildable boot image without duplicating the
shared STM32 and YiCore sources.

Author: Don  
Date: 2026-07-27  
Version: 1.0.0

This is a compile-safe scaffold. Flash partitioning, signed update, rollback,
application validation, and application jump are deliberately not active yet.
It must not be used as a production bootloader until those policies are fixed.
