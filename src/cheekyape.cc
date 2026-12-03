// generated from file 'src/cheekyape.dsp' by dsp2cc:
// Code generated with Faust 2.85.9 (https://faust.grame.fr)


namespace cheekyape {

class Dsp: public PluginLV2 {
private:
	uint32_t fSampleRate;
	FAUSTFLOAT fEntry0;
	FAUSTFLOAT	*fEntry0_;
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT	*fHslider0_;
	double fRec1[2];
	double fConst0;
	double fConst1;
	double fConst2;
	double fConst3;
	double fConst4;
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT	*fHslider1_;
	double fRec3[2];
	double fConst5;
	FAUSTFLOAT fHslider2;
	FAUSTFLOAT	*fHslider2_;
	double fRec5[2];
	double fConst6;
	double fConst7;
	double fConst8;
	double fVec0[2];
	double fConst9;
	double fConst10;
	double fRec7[2];
	double fRec6[3];
	double fRec4[3];
	double fRec2[4];
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT	*fHslider3_;
	double fRec8[2];
	double fConst11;
	double fConst12;
	double fConst13;
	double fConst14;
	double fConst15;
	double fConst16;
	double fConst17;
	double fConst18;
	double fConst19;
	double fConst20;
	double fConst21;
	double fRec9[5];
	double fVec1[2];
	double fRec0[2];

	void connect(uint32_t port,void* data);
	void clear_state_f();
	void init(uint32_t sample_rate);
	void compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0);

	static void clear_state_f_static(PluginLV2*);
	static void init_static(uint32_t sample_rate, PluginLV2*);
	static void compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2*);
	static void del_instance(PluginLV2 *p);
	static void connect_static(uint32_t port,void* data, PluginLV2 *p);
public:
	Dsp();
	~Dsp();
};



Dsp::Dsp()
	: PluginLV2() {
	version = PLUGINLV2_VERSION;
	id = "cheekyape";
	name = N_("Cheeky Ape");
	mono_audio = compute_static;
	stereo_audio = 0;
	set_samplerate = init_static;
	activate_plugin = 0;
	connect_ports = connect_static;
	clear_state = clear_state_f_static;
	delete_instance = del_instance;
}

Dsp::~Dsp() {
}

inline void Dsp::clear_state_f()
{
	for (int l0 = 0; l0 < 2; l0 = l0 + 1) fRec1[l0] = 0.0;
	for (int l1 = 0; l1 < 2; l1 = l1 + 1) fRec3[l1] = 0.0;
	for (int l2 = 0; l2 < 2; l2 = l2 + 1) fRec5[l2] = 0.0;
	for (int l3 = 0; l3 < 2; l3 = l3 + 1) fVec0[l3] = 0.0;
	for (int l4 = 0; l4 < 2; l4 = l4 + 1) fRec7[l4] = 0.0;
	for (int l5 = 0; l5 < 3; l5 = l5 + 1) fRec6[l5] = 0.0;
	for (int l6 = 0; l6 < 3; l6 = l6 + 1) fRec4[l6] = 0.0;
	for (int l7 = 0; l7 < 4; l7 = l7 + 1) fRec2[l7] = 0.0;
	for (int l8 = 0; l8 < 2; l8 = l8 + 1) fRec8[l8] = 0.0;
	for (int l9 = 0; l9 < 5; l9 = l9 + 1) fRec9[l9] = 0.0;
	for (int l10 = 0; l10 < 2; l10 = l10 + 1) fVec1[l10] = 0.0;
	for (int l11 = 0; l11 < 2; l11 = l11 + 1) fRec0[l11] = 0.0;
}

void Dsp::clear_state_f_static(PluginLV2 *p)
{
	static_cast<Dsp*>(p)->clear_state_f();
}

inline void Dsp::init(uint32_t sample_rate)
{
	fSampleRate = sample_rate;
	fConst0 = std::min<double>(1.92e+05, std::max<double>(1.0, static_cast<double>(fSampleRate)));
	fConst1 = mydsp_faustpower2_f(fConst0);
	fConst2 = 8.0 * fConst1;
	fConst3 = 4.0 * fConst0;
	fConst4 = 24.0 * fConst1;
	fConst5 = 2.0 * fConst0;
	fConst6 = std::tan(15.707963267948966 / fConst0);
	fConst7 = 1.0 / fConst6;
	fConst8 = 1.0 - fConst7;
	fConst9 = 1.073313097674993 / fConst6;
	fConst10 = 1.0 / (fConst7 + 1.0);
	fConst11 = 1.3474886655999987e-12 * fConst1;
	fConst12 = 2.2584179199999993e-08 * fConst0;
	fConst13 = mydsp_faustpower3_f(fConst0);
	fConst14 = 1.2803619839999997e-17 * fConst13;
	fConst15 = fConst0 * (fConst14 + (fConst12 + -0.0001836159999999999 - fConst11)) + 1.0;
	fConst16 = 5.121447935999999e-17 * fConst13;
	fConst17 = 2.6949773311999973e-12 * fConst1;
	fConst18 = fConst0 * (fConst17 + -0.0003672319999999998 - fConst16) + 4.0;
	fConst19 = fConst1 * (7.682171903999998e-17 * fConst1 + -4.5168358399999986e-08) + 6.0;
	fConst20 = fConst0 * (0.0003672319999999998 - fConst17 - fConst16) + 4.0;
	fConst21 = 1.0 / (fConst0 * (fConst12 + 0.0001836159999999999 + fConst11 + fConst14) + 1.0);
	clear_state_f();
}

void Dsp::init_static(uint32_t sample_rate, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->init(sample_rate);
}

void always_inline Dsp::compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0)
{
#define fEntry0 (*fEntry0_)
#define fHslider0 (*fHslider0_)
#define fHslider1 (*fHslider1_)
#define fHslider2 (*fHslider2_)
#define fHslider3 (*fHslider3_)
	int iSlow0 = static_cast<double>(fEntry0) > 0.5;
	double fSlow1 = 0.0010000000000000009 * static_cast<double>(fHslider0);
	double fSlow2 = 0.0010000000000000009 * static_cast<double>(fHslider1);
	double fSlow3 = 0.0010000000000000009 * static_cast<double>(fHslider2);
	double fSlow4 = 0.0010000000000000009 * static_cast<double>(fHslider3);
	for (int i0 = 0; i0 < count; i0 = i0 + 1) {
		fRec1[0] = fSlow1 + 0.999 * fRec1[1];
		double fTemp0 = 3.9439026322870184e-13 * fRec1[0];
		double fTemp1 = 0.1 * fRec1[0] * (fTemp0 + -3.0762440531838733e-12) + -3.20065481095605e-12;
		double fTemp2 = fConst2 * fTemp1;
		double fTemp3 = 3.8627201781655145e-07 * fRec1[0];
		double fTemp4 = fConst3 * (0.1 * fRec1[0] * (fTemp3 + -3.0129217389691e-06) + -3.1069713927060452e-06);
		double fTemp5 = 0.00469061876247505 * fRec1[0];
		double fTemp6 = 2.0 * (0.1 * fRec1[0] * (fTemp5 + -0.036586826347305375) + -0.011181450236736343);
		double fTemp7 = fTemp6 + fTemp4;
		double fTemp8 = fConst0 * (fTemp7 + fTemp2) + -1.0;
		double fTemp9 = 0.1 * fRec1[0] * (fTemp0 + -3.943902632287018e-12) + -2.3321285732738018e-12;
		double fTemp10 = fConst2 * fTemp9;
		double fTemp11 = 2.0 * (0.1 * fRec1[0] * (fTemp5 + -0.057225548902195625) + -0.0008620889592912212);
		double fTemp12 = fConst3 * (0.1 * fRec1[0] * (fTemp3 + -4.70184839780105e-06) + -2.25716228329007e-06);
		double fTemp13 = fConst4 * fTemp1;
		fRec3[0] = fSlow2 + 0.999 * fRec3[1];
		double fTemp14 = 0.1 * fRec3[0] * (1.0498051516015588e-07 * fRec3[0] + -1.0498051516015588e-06) + -1.1569902575800779e-08;
		double fTemp15 = fConst3 * fTemp14;
		double fTemp16 = 2.0 * (0.1 * fRec3[0] * (0.000469061876247505 * fRec3[0] + -0.004467255964261952) + -0.000499090994202072);
		double fTemp17 = fConst0 * (fTemp16 + fTemp15) + -1.0;
		double fTemp18 = fConst5 * (0.1 * fRec3[0] * (0.00044672559642619525 * fRec3[0] + -0.00469061876247505) + -4.9456990780344075e-05);
		fRec5[0] = fSlow3 + 0.999 * fRec5[1];
		double fTemp19 = 4.84e-10 * fRec5[0] + 4.8884e-10;
		double fTemp20 = fConst3 * fTemp19;
		double fTemp21 = 2.0 * (2.2e-06 * fRec5[0] + 0.000222222);
		double fTemp22 = fConst0 * (fTemp21 + fTemp20) + 1.0;
		double fTemp23 = static_cast<double>(input0[i0]);
		double fTemp24 = std::min<double>(2e+01 * mydsp_faustpower2_f(std::max<double>(0.0, std::min<double>(1.0, -(0.0375 * (1.0 - std::sqrt(std::max<double>(0.0, 53.333333333333336 * (0.6666666666666666 * (fTemp23 + 4.5) + 1.0) + 1.0))))))), fTemp23 + 5.0) + -5.0;
		double fTemp25 = fTemp24 / std::sqrt(std::sqrt(mydsp_faustpower4_f(0.2777777777777778 * std::fabs(1.073313097674993 * fTemp24)) + 1.0));
		fVec0[0] = fTemp25;
		fRec7[0] = fConst10 * (fConst9 * (fTemp25 - fVec0[1]) - fConst8 * fRec7[1]);
		fRec6[0] = fRec7[0] - (fRec6[1] * (2.0 - fConst2 * fTemp19) + fRec6[2] * (fConst0 * (fTemp20 - fTemp21) + 1.0)) / fTemp22;
		double fTemp26 = fConst5 * ((0.0022 * fRec5[0] + 0.002222) * (fRec6[0] - fRec6[2]) / fTemp22);
		double fTemp27 = std::fabs(fTemp26);
		double fTemp28 = 1e+04 * (fRec5[0] + 1.0) + 1.0;
		double fTemp29 = static_cast<double>((fTemp26 > 0.0) - (fTemp26 < 0.0)) * std::min<double>(fTemp27, 0.0452892 * asinh(198412698.41269842 * (fTemp27 / fTemp28)));
		double fTemp30 = std::exp(22.080319369739364 * fTemp29);
		double fTemp31 = 1.0 / fTemp30;
		double fTemp32 = (fTemp29 + 2.52e-09 * fTemp28 * (fTemp30 - fTemp31) - fTemp26) / (5.564240481174319e-08 * fTemp28 * (fTemp30 + fTemp31) + 1.0);
		double fTemp33 = std::exp(22.080319369739364 * (fTemp29 - fTemp32));
		double fTemp34 = 1.0 / fTemp33;
		double fTemp35 = fTemp26 + fTemp32;
		double fTemp36 = (fTemp29 + 2.52e-09 * fTemp28 * (fTemp33 - fTemp34) - fTemp35) / (5.564240481174319e-08 * fTemp28 * (fTemp33 + fTemp34) + 1.0);
		double fTemp37 = fTemp32 + fTemp36;
		double fTemp38 = std::exp(22.080319369739364 * (fTemp29 - fTemp37));
		double fTemp39 = 1.0 / fTemp38;
		double fTemp40 = fTemp35 + fTemp36;
		double fTemp41 = (fTemp29 + 2.52e-09 * fTemp28 * (fTemp38 - fTemp39) - fTemp40) / (5.564240481174319e-08 * fTemp28 * (fTemp38 + fTemp39) + 1.0);
		double fTemp42 = fTemp37 + fTemp41;
		double fTemp43 = std::exp(22.080319369739364 * (fTemp29 - fTemp42));
		double fTemp44 = 1.0 / fTemp43;
		double fTemp45 = fTemp40 + fTemp41;
		double fTemp46 = (fTemp29 + 2.52e-09 * fTemp28 * (fTemp43 - fTemp44) - fTemp45) / (5.564240481174319e-08 * fTemp28 * (fTemp43 + fTemp44) + 1.0);
		double fTemp47 = fTemp42 + fTemp46;
		double fTemp48 = std::exp(22.080319369739364 * (fTemp29 - fTemp47));
		double fTemp49 = 1.0 / fTemp48;
		double fTemp50 = fTemp45 + fTemp46;
		double fTemp51 = (fTemp29 + 2.52e-09 * fTemp28 * (fTemp48 - fTemp49) - fTemp50) / (5.564240481174319e-08 * fTemp28 * (fTemp48 + fTemp49) + 1.0);
		double fTemp52 = fTemp47 + fTemp51;
		double fTemp53 = std::exp(22.080319369739364 * (fTemp29 - fTemp52));
		double fTemp54 = 1.0 / fTemp53;
		double fTemp55 = fRec7[0] + fTemp29 - (fTemp52 + (fTemp29 + 2.52e-09 * fTemp28 * (fTemp53 - fTemp54) - (fTemp50 + fTemp51)) / (5.564240481174319e-08 * fTemp28 * (fTemp53 + fTemp54) + 1.0));
		fRec4[0] = fTemp55 / std::sqrt(std::sqrt(mydsp_faustpower4_f(0.2777777777777778 * std::fabs(fTemp55)) + 1.0)) - (fRec4[1] * (-2.0 - fConst2 * fTemp14) + fRec4[2] * (fConst0 * (fTemp15 - fTemp16) + -1.0)) / fTemp17;
		double fTemp56 = fRec4[0] * (fTemp18 + -0.9523809523809523) - 1.9047619047619047 * fRec4[1] + fRec4[2] * (-0.9523809523809523 - fTemp18);
		fRec2[0] = fTemp56 / (fTemp17 * std::sqrt(std::sqrt(mydsp_faustpower4_f(0.2777777777777778 * std::fabs(fTemp56 / fTemp17)) + 1.0))) - (fRec2[1] * (fConst0 * (fTemp6 - fTemp4 - fTemp13) + -3.0) + fRec2[2] * (fConst0 * (fTemp13 - fTemp7) + -3.0) + fRec2[3] * (fConst0 * (fTemp4 - fTemp6 - fTemp2) + -1.0)) / fTemp8;
		double fTemp57 = fTemp11 + fTemp12;
		double fTemp58 = fConst4 * fTemp9;
		double fTemp59 = fRec2[0] * (fConst0 * (fTemp57 + fTemp10) + -1.0) + fRec2[1] * (fConst0 * (fTemp11 - fTemp12 - fTemp58) + -3.0) + fRec2[2] * (fConst0 * (fTemp58 - fTemp57) + -3.0) + fRec2[3] * (fConst0 * (fTemp12 - fTemp11 - fTemp10) + -1.0);
		double fTemp60 = fTemp8 * std::sqrt(std::sqrt(mydsp_faustpower4_f(0.2777777777777778 * std::fabs(fTemp59 / fTemp8)) + 1.0));
		fRec8[0] = fSlow4 + 0.999 * fRec8[1];
		double fTemp61 = fTemp59 * std::pow(0.1 * fRec8[0], 2.7);
		double fTemp62 = 0.93 * (fTemp61 / (fTemp60 * std::sqrt(std::sqrt(mydsp_faustpower4_f(0.2777777777777778 * std::fabs(fTemp61 / fTemp60)) + 1.0))));
		fRec9[0] = fTemp62 - fConst21 * (fConst20 * fRec9[1] + fConst19 * fRec9[2] + fConst18 * fRec9[3] + fConst15 * fRec9[4]);
		double fTemp63 = ((iSlow0) ? fConst21 * (0.9999999999999967 * fRec9[0] + 3.9999999999999867 * fRec9[1] + 5.9999999999999805 * fRec9[2] + 3.9999999999999867 * fRec9[3] + 0.9999999999999967 * fRec9[4]) : fTemp62);
		fVec1[0] = fTemp63;
		fRec0[0] = -(fConst10 * (fConst8 * fRec0[1] - fConst7 * (fTemp63 - fVec1[1])));
		output0[i0] = static_cast<FAUSTFLOAT>(fRec0[0]);
		fRec1[1] = fRec1[0];
		fRec3[1] = fRec3[0];
		fRec5[1] = fRec5[0];
		fVec0[1] = fVec0[0];
		fRec7[1] = fRec7[0];
		fRec6[2] = fRec6[1];
		fRec6[1] = fRec6[0];
		fRec4[2] = fRec4[1];
		fRec4[1] = fRec4[0];
		for (int j0 = 3; j0 > 0; j0 = j0 - 1) {
			fRec2[j0] = fRec2[j0 - 1];
		}
		fRec8[1] = fRec8[0];
		for (int j1 = 4; j1 > 0; j1 = j1 - 1) {
			fRec9[j1] = fRec9[j1 - 1];
		}
		fVec1[1] = fVec1[0];
		fRec0[1] = fRec0[0];
	}
#undef fEntry0
#undef fHslider0
#undef fHslider1
#undef fHslider2
#undef fHslider3
}

void __rt_func Dsp::compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->compute(count, input0, output0);
}


void Dsp::connect(uint32_t port,void* data)
{
	switch ((PortIndex)port)
	{
	case GAIN: 
		fHslider2_ = (float*)data; // , 5.0, 0.0, 1e+01, 0.1 
		break;
	case HIGH: 
		fHslider1_ = (float*)data; // , 5.0, 0.0, 1e+01, 0.1 
		break;
	case LEVEL: 
		fHslider3_ = (float*)data; // , 5.0, 0.0, 1e+01, 0.1 
		break;
	case LOW: 
		fHslider0_ = (float*)data; // , 5.0, 0.0, 1e+01, 0.1 
		break;
	case OUTPUT: 
		fEntry0_ = (float*)data; // , 0.0, 0.0, 1.0, 1.0 
		break;
	default:
		break;
	}
}

void Dsp::connect_static(uint32_t port,void* data, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->connect(port, data);
}


PluginLV2 *plugin() {
	return new Dsp();
}

void Dsp::del_instance(PluginLV2 *p)
{
	delete static_cast<Dsp*>(p);
}

/*
typedef enum
{
   GAIN, 
   HIGH, 
   LEVEL, 
   LOW, 
   OUTPUT, 
} PortIndex;
*/

} // end namespace cheekyape
