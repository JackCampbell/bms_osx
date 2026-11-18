/* Link stand-in for RAD Telemetry's libtelemetryx86.link.a, which tier0's VPC still lists.
   Retail tier0 has no Telemetry calls; these only satisfy --no-undefined. TMERR_DISABLED = 1. */
int tmLoadTelemetryEx(int a, int b) { return 1; }
int tmStartup(void) { return 1; }
int tmInitializeContext(void *ctx, void *arena, unsigned size) { return 1; }
void tmShutdown(void) { }
