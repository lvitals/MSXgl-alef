;------------------------------------------------------------------------------
; Application signature (APP_SIGN): creator name and application number,
; two characters each (APP_COMPANY, APP_ID)
;------------------------------------------------------------------------------
#if APP_SIGN
	.globl	g_AppSignature
g_AppSignature:
	.ascii	STR(APP_COMPANY)
	.ascii	STR(APP_ID)
#endif
