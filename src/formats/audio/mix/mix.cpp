#include "formats/audio/mix/mix.h"
#include "staple/utility/utility.h"

int64_t formats::layer_frames ( const sound_layer& layer, int32_t rate ) {

	if ( !layer.sound || layer.sound->rate <= 0 || layer.sound->channels <= 0 || layer.pitch <= 0.0f )
		return 0;

	double step = static_cast < double > ( layer.sound->rate ) * static_cast < double > ( layer.pitch ) / static_cast < double > ( rate );
	int64_t source = sound_frames ( *layer.sound );

	return static_cast < int64_t > ( static_cast < double > ( layer.delay ) * rate ) + static_cast < int64_t > ( static_cast < double > ( source ) / step );

}

bool formats::mix_sound_layers ( const staple::list < sound_layer >& layers, int32_t rate, sound_pcm& out, float& peak ) {

	out = sound_pcm ( );
	peak = 0.0f;

	if ( rate <= 0 )
		return false;

	int64_t total = 0;
	int64_t limit = static_cast < int64_t > ( mix_seconds_limit * rate );

	for ( const sound_layer& layer : layers )
		total = staple::max ( total, layer_frames ( layer, rate ) );

	total = staple::min ( total, limit );

	if ( total <= 0 )
		return false;

	staple::list < float > sum;

	sum.fill ( static_cast < size_t > ( total * 2 ), 0.0f );

	for ( const sound_layer& layer : layers ) {

		if ( !layer.sound || layer.sound->rate <= 0 || layer.sound->channels <= 0 || layer.pitch <= 0.0f )
			continue;

		const sound_pcm& sound = *layer.sound;
		int32_t channels = sound.channels;
		int64_t source = sound_frames ( sound );
		double step = static_cast < double > ( sound.rate ) * static_cast < double > ( layer.pitch ) / static_cast < double > ( rate );
		int64_t start = static_cast < int64_t > ( static_cast < double > ( layer.delay ) * rate );
		float gain = layer.gain / 32768.0f;

		for ( int64_t frame = start; frame < total; frame++ ) {

			double position = static_cast < double > ( frame - start ) * step;
			int64_t index = static_cast < int64_t > ( position );

			if ( index >= source )
				break;

			float blend = static_cast < float > ( position - static_cast < double > ( index ) );
			int64_t next = index + 1 < source ? index + 1 : index;

			for ( int32_t side = 0; side < 2; side++ ) {

				int32_t channel = side < channels ? side : 0;
				float a = static_cast < float > ( sound.samples [ static_cast < size_t > ( index * channels + channel ) ] );
				float b = static_cast < float > ( sound.samples [ static_cast < size_t > ( next * channels + channel ) ] );

				sum [ static_cast < size_t > ( frame * 2 + side ) ] += ( a + ( b - a ) * blend ) * gain;

			}

		}

	}

	for ( float value : sum )
		peak = staple::max ( peak, value < 0.0f ? -value : value );

	float scale = peak > 1.0f ? 32767.0f / peak : 32767.0f;

	out.rate = rate;
	out.channels = 2;
	out.samples.resize ( sum.size ( ) );

	for ( size_t i = 0; i < sum.size ( ); i++ )
		out.samples [ i ] = static_cast < int16_t > ( staple::clamp ( sum [ i ] * scale, -32768.0f, 32767.0f ) );

	return true;

}