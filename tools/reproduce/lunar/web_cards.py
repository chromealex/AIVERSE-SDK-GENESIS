"""English catalogue for the lunar site guide. Dates are lunar events in UTC.
See docs/lunar-web/README.md for the source tables. Do not copy launch dates
from the older lander entries in the raw coordinates catalogue.
"""
from datetime import date

EXTRA = {
    'Luna2':'1959-09-13', 'Ranger4':'1962-04-26', 'Luna5':'1965-05-12',
    'Luna7':'1965-10-07', 'Luna8':'1965-12-06', 'Luna9':'1966-02-03',
    'Surveyor1':'1966-06-02', 'Surveyor2':'1966-09-23', 'Surveyor4':'1967-07-17',
    'LunarOrbiter1':'1966-10-29', 'Luna13':'1966-12-24', 'LunarOrbiter3':'1967-10-09',
    'LunarOrbiter2':'1967-10-11', 'LunarOrbiter5':'1968-01-31', 'Luna15':'1969-07-21',
    'Luna16':'1970-09-20', 'Luna17':'1970-11-17', 'Lunokhod1':'1970-11-17',
    'A14_LMAS':'1971-02-07', 'A15_LMAS':'1971-08-03', 'Luna18':'1971-09-11',
    'Luna20':'1972-02-21', 'A16_PFS2':'1972-05-29', 'A17_LMAS':'1972-12-15',
    'Luna21':'1973-01-15', 'Lunokhod2':'1973-01-15', 'Luna23':'1974-11-06',
    'Luna24':'1976-08-18', 'Hiten':'1993-04-10', 'LunarProspector':'1999-07-31',
    'SMART1':'2006-09-03', 'Chandrayaan1_MIP':'2008-11-14', 'Okina':'2009-02-12',
    'ChangE1':'2009-03-01', 'Kaguya':'2009-06-10', 'LCROSS_SSC':'2009-10-09',
    'Yutu2':'2019-01-03', 'ChangE5_Ascent':'2020-12-07', 'Rashid':'2023-04-25',
    'SoraQ_M1':'2023-04-25', 'Pragyan':'2023-08-23', 'LEV1':'2024-01-19',
    'LEV2':'2024-01-19', 'ChangE6_Rover':'2024-06-01', 'MAPP':'2025-03-06',
    'YAOKI':'2025-03-06', 'Grace':'2025-03-06', 'Tenacious':'2025-06-05',
}

GROUPS = {
    'USSR':'Luna2 Luna5 Luna7 Luna8 Luna9 Luna13 Luna15 Luna16 Luna17 Luna18 Luna20 Luna21 Luna23 Luna24 Lunokhod1 Lunokhod2',
    'Russia':'Luna25', 'Israel':'Beresheet', 'Europe (ESA)':'SMART1',
    'China':'ChangE1 ChangE3 ChangE4 ChangE5 ChangE6 ChangE5_Ascent ChangE6_Rover ChangE5T1_Booster Yutu1 Yutu2 Longjiang2',
    'India':'Vikram1 Vikram2 Chandrayaan1_MIP Pragyan',
    'Japan':'SLIM Kaguya Hiten Okina HakutoR1 HakutoR2 LEV1 LEV2 SoraQ_M1 YAOKI',
    'UAE':'Rashid', 'Luxembourg':'Tenacious',
    'USA':'LunarProspector LCROSS LCROSS_SSC GRAIL_A GRAIL_B LADEE F9_2026 BlueGhost1 IM1 IM2 MAPP Grace',
}
COUNTRY = {key:country for country,ids in GROUPS.items() for key in ids.split()}
NOTES = {}
def note(ids, text):
    for key in ids.split():
        NOTES[key] = text

note('Luna17 Luna21','Landing platform with folding ramps for the Lunokhod rover.')
note('Lunokhod1','Final parking site of an eight-wheeled rover carrying a laser reflector. Its 10.5 km track is reconstructed past the craters named along the way.')
note('Lunokhod2','Final parking site of an eight-wheeled rover carrying a laser reflector. The track joins 23 measured positions of its 39 km drive.')
note('Luna2','First spacecraft to reach the surface of the Moon.')
note('Luna5 Luna7 Luna8 Luna25','The spacecraft struck the Moon during its landing attempt.')
note('Luna9','First successful soft landing on the Moon. The probe sent back panoramic images.')
note('Luna13','A robotic station that tested the mechanical properties of lunar soil.')
note('Luna15 Luna18','Sample return mission lost during descent.')
note('Luna16 Luna20 Luna24 ChangE5 ChangE6','The descent stage stayed behind when lunar samples left for Earth.')
note('Luna23','The spacecraft landed on its side and could not return a soil sample.')
note('ChangE3 ChangE4','Robotic station that deployed a Yutu rover to study the lunar surface.')
note('Yutu1','Six-wheeled rover equipped with ground-penetrating radar. The track follows its published 114 m route map.')
note('Yutu2','Six-wheeled rover equipped with ground-penetrating radar. The track follows the route map to March 2019. The rest to its place in October 2020, 385 m from the lander, is reconstructed.')
note('ChangE6_Rover','Small rover carried to the far side by the sample return lander.')
note('ChangE5_Ascent','The ascent stage returned to the Moon after transferring its samples.')
note('ChangE5T1_Booster','Upper stage attributed to the lunar return test mission.')
note('Longjiang2','Small satellite that photographed the Moon and Earth from lunar orbit.')
note('Vikram1 Beresheet HakutoR1 HakutoR2','The lander was lost during its final descent.')
note('Vikram2','Chandrayaan-3 lander that delivered the Pragyan rover.')
note('Pragyan','Rover that measured the chemical composition of lunar soil. Track and parking place are reconstructed from the published order of its drives.')
note('SLIM','Precision landing demonstrator that delivered two small robots.')
note('LEV1','Small hopping robot that relayed data from the surface.')
note('LEV2 SoraQ_M1','A compact camera robot designed to unfold and roll across the surface.')
note('Rashid Tenacious','Research rover lost with its carrier during descent.')
note('IM1 IM2','Nova-C lander carrying scientific instruments and technology demonstrations.')
note('MAPP YAOKI','Compact rover carried aboard the Athena lander.')
note('Grace','Rocket-powered hopper carried by Athena to test short flights.')
note('BlueGhost1','Robotic lander that delivered ten NASA payloads to Mare Crisium.')
note('F9_2026','Falcon 9 upper stage from the Blue Ghost and HAKUTO-R launch.')
note('Surveyor2 Surveyor4','Contact was lost before the planned soft landing.')
note('Surveyor3','Apollo 12 astronauts retrieved its camera and other parts for study.')
note('Hiten SMART1 ChangE1 Kaguya LunarProspector','Lunar orbiter that ended its mission on the surface.')
note('Okina','Relay satellite for the Kaguya mission on the far side of the Moon.')
note('LCROSS','The Centaur stage excavated a plume in Cabeus crater.')
note('LCROSS_SSC','This spacecraft analysed the plume from the Centaur impact before following it down.')
note('Chandrayaan1_MIP','Probe released by Chandrayaan-1 to study the lunar environment during descent.')
note('GRAIL_A GRAIL_B','One of two spacecraft that mapped variations in lunar gravity.')
note('LADEE','Orbiter that investigated lunar dust and the thin exosphere.')
note('A16_PFS2','Apollo 16 subsatellite that studied fields and particles around the Moon.')

APOLLO = {
    'LRRR':'A mirror array used to measure the Earth–Moon distance with laser pulses.',
    'PSE':'Seismometer designed to detect moonquakes and impacts.',
    'ALSEP':'Central station that powered and relayed data from surface experiments.',
    'SEP':'Radio experiment that probed the electrical properties of the ground.',
    'LRV':'Electric rover used by the crew to travel between sampling sites. The tracks follow its navigation readings, good to about 100 m.',
    'SIVB':'Saturn V upper stage directed into the Moon for seismic measurements.',
    'LMAS':'Ascent stage sent back to the surface after the crew returned to orbit.',
}
LANDED = set(('Luna9 Luna13 Luna16 Luna17 Luna20 Luna21 Luna23 Luna24 Lunokhod1 Lunokhod2 '
              'Surveyor1 Surveyor3 Surveyor5 Surveyor6 Surveyor7 ChangE3 ChangE4 ChangE5 ChangE6 '
              'Yutu1 Yutu2 ChangE6_Rover Vikram2 Pragyan SLIM LEV1 LEV2 IM1 IM2 BlueGhost1 MAPP YAOKI Grace').split())


MONTHS = 'jan feb mar apr may jun jul aug sep oct nov dec'.split()
OUTCOMES = {}


def outcome(ids, text):
    for key in ids.split():
        OUTCOMES[key] = text


outcome('Ranger4', 'Failed · An onboard timer stopped working.')
outcome('Ranger6', 'Partial failure · A short circuit disabled the cameras.')
outcome('Luna5 Luna7', 'Lost · Attitude control failed before landing.')
outcome('Luna8', 'Lost · A punctured airbag sent the craft spinning.')
outcome('Luna15 Luna18', 'Lost during descent · Exact cause uncertain.')
outcome('Luna23', 'Sample return failed · The hard landing damaged the drill.')
outcome('Luna25', 'Lost · The engine fired too long during an orbital manoeuvre.')
outcome('Surveyor2', 'Lost · One of three steering engines failed to ignite.')
outcome('Surveyor4', 'Signal lost during descent · Cause unknown.')
outcome('LunarOrbiter3', 'Partial success · The film transport jammed during readout.')
outcome('Lunokhod1', 'Contact ended in 1971 · The passive laser reflector remains in use.')
outcome('Lunokhod2', 'Contact ended in 1973 · Dust may have caused overheating.')
outcome('Yutu1', 'Mission ended · A control fault stopped the wheels. Instruments kept working.')
outcome('Yutu2', 'Current status unconfirmed · No confirmed movement since March 2024.')
outcome('ChangE3', 'Rover deployed · Current lander status unconfirmed.')
outcome('ChangE4', 'Reported active · The lander continues science observations.')
outcome('IM1', 'Mission ended · A landing leg broke and the lander tipped over.')
outcome('IM2', 'Mission ended early · The lander tipped over, limiting solar power.')
outcome('MAPP YAOKI Grace', 'Not deployed · Athena landed on its side.')
outcome('Beresheet', 'Lost · The main engine restarted too late to slow the descent.')
outcome('Vikram1', 'Lost · Excessive braking pushed the lander off its planned trajectory.')
outcome('HakutoR1 SoraQ_M1 Rashid', 'Lost · The lander misjudged its altitude and ran out of fuel.')
outcome('HakutoR2 Tenacious', 'Lost · The laser rangefinder supplied altitude data too late.')
outcome('SLIM', 'Mission ended · Loss of engine thrust left the lander tilted.')
outcome('Vikram2 Pragyan', 'Mission complete · No signal after the first lunar night.')
outcome('BlueGhost1', 'Mission complete · Operations ended after lunar sunset.')
outcome('ChangE5T1_Booster F9_2026', 'Spent rocket stage · No active mission.')
outcome('A16_PFS2', 'Mission ended early · Its low orbit decayed rapidly.')
outcome('S3_Retrorocket S5_Retrorocket S6_Retrorocket', 'Discarded as planned during descent.')


# Status describes surface operations. Impact experiments and spent stages
# are retired, not failed landings. Passive reflectors do not drive a rover.
NEVER_STARTED = set(('Luna5 Luna7 Luna8 Luna15 Luna18 Luna25 Surveyor2 Surveyor4 '
                     'Beresheet Vikram1 HakutoR1 SoraQ_M1 Rashid HakutoR2 Tenacious '
                     'MAPP YAOKI Grace Ranger4 Ranger6').split())


def state(key):
    if key in NEVER_STARTED:
        return 'failed'
    if key == 'ChangE4':
        return 'operating'
    if key in ('ChangE3', 'Yutu2'):
        return 'unknown'
    return 'inactive'


def card(obj):
    key = obj['id']
    day = date.fromisoformat(EXTRA.get(key, obj.get('date')))
    country = COUNTRY.get(key)
    desc = NOTES.get(key)
    landing = key in LANDED
    if key.startswith(('A1','Surveyor','Ranger','LunarOrbiter','S3_','S5_','S6_')):
        country = 'USA'
        if key.startswith('A1'):
            part = key.split('_')[1]
            landing = part not in ('SIVB','LMAS','PFS2')
            if part == 'LM':
                desc = obj['object'] + '. The crew used it as a launch platform.'
            elif part in APOLLO:
                desc = APOLLO[part]
        elif not desc:
            if key.startswith('Surveyor'):
                desc = 'Robotic station that photographed the terrain and tested landing conditions.'
            elif key.startswith('Ranger'):
                desc = 'Probe designed to photograph the surface on its way down.'
            elif key.startswith('LunarOrbiter'):
                desc = 'Mapping orbiter used to survey potential landing sites.'
            else:
                desc = 'Braking motor released by the Surveyor lander during descent.'
    if not country or not desc:
        raise ValueError(f'Incomplete lunar site card for {key}')
    event = 'Mission landing' if landing else 'Impact'
    if key == 'Surveyor4':
        event = 'Contact lost'
    status = OUTCOMES.get(key, 'Mission complete' if landing else 'Mission ended at impact')
    if key.endswith('_LRRR'):
        status = 'In use · Passive reflector for laser ranging.'
    stamp = f'{day.year:04d} {MONTHS[day.month - 1]} {day.day:02d}'
    return [country, event, stamp, desc, status, state(key)]
