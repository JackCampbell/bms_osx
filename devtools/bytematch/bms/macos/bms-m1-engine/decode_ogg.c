#include <stdio.h>
#include <stdlib.h>
#include <vorbis/vorbisfile.h>

int main(int argc, char **argv)
{
	OggVorbis_File vf;
	if (argc < 2)
	{
		fprintf(stderr, "usage: decode_ogg <file.ogg>\n");
		return 2;
	}
	if (ov_fopen(argv[1], &vf) != 0)
	{
		fprintf(stderr, "ov_fopen failed for %s\n", argv[1]);
		return 1;
	}
	vorbis_info *info = ov_info(&vf, -1);
	long samples = (long)ov_pcm_total(&vf, -1);
	printf("ogg %s: channels=%d rate=%ld pcm_samples=%ld\n",
		argv[1], info->channels, (long)info->rate, samples);
	char buf[4096];
	int bitstream = 0;
	long decoded = 0;
	while (1)
	{
		long n = ov_read(&vf, buf, sizeof(buf), 0, 2, 1, &bitstream);
		if (n <= 0)
			break;
		decoded += n;
	}
	printf("decoded_bytes=%ld\n", decoded);
	ov_clear(&vf);
	return decoded > 0 ? 0 : 1;
}
