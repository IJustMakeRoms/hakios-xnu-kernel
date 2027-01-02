/* SPDX-License-Identifier: APSL-2.0 */
/*
 * HakiOS Intel PC UEFI entry point.
 * This milestone validates the x86-64 UEFI entry ABI and prints a diagnostic.
 * It does not claim to boot XNU; kernel loading and the protected-mode handoff
 * are deliberately left for the next implementation stage.
 */
#include "efi.h"
#define EFI_SUCCESS 0
#define EFI_UNSUPPORTED 0x8000000000000003ULL
efi_status EFIAPI efi_main(efi_handle image, efi_system_table *system_table)
{
 static const efi_char16 message[] = {
  'H','a','k','i','O','S',' ','x','8','6','-','6','4',' ','U','E','F','I',' ','l','o','a','d','e','r','\r','\n',
  'F','i','r','m','w','a','r','e',' ','e','n','t','r','y',' ','s','u','c','c','e','s','s','f','u','l','.','\r','\n',
  'X','N','U',' ','k','e','r','n','e','l',' ','h','a','n','d','o','f','f',' ','n','o','t',' ','a','v','a','i','l','a','b','l','e',' ','y','e','t','.','\r','\n',0
 };
 (void)image;
 if (!system_table || !system_table->console_out || !system_table->console_out->output_string)
  return EFI_UNSUPPORTED;
 system_table->console_out->output_string(system_table->console_out, message);
 return EFI_SUCCESS;
}
