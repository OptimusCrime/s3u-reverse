"""Round groups: the not-yet-verified game functions of each agent group, by source file.

Usage: python tools/round_groups.py [group]   (no group: counts only)
Round 14 (network, part 1). Edit GROUPS for the next round.
"""
import csv,collections,sys
GROUPS={
 'protocol':['Dirk/protocol.cpp','unnamed: protocol.cpp..Synchronize.cpp'],
 'lobbyclient':['Dirk/lobbyclient.cpp','unnamed: lobbyclient.cpp..Lobby.cpp','unnamed: Dsound.cpp..lobbyclient.cpp'],
 'lobby':['Dirk/Lobby.cpp','unnamed: Lobby.cpp..graphicsdata.cpp'],
 'net':['Dirk/Net.cpp','Dirk/MenuNetThread.cpp','Dirk/nethelp.cpp','unnamed: Net.cpp..netdialogs.cpp','unnamed: nethelp.cpp..Pathing.cpp','unnamed: MenuNetThread.cpp..MenuShared.cpp'],
 'session':['DirectX/netsession.cpp','DirectX/Dplay.cpp','DirectX/Dsound.cpp','Win32/Internet.cpp','unnamed: Registry.cpp..Internet.cpp'],
}
rows=list(csv.DictReader(open('re/functions.csv',encoding='utf-8')))
for g,files in GROUPS.items():
    l=[r for r in rows if r['category']=='game' and r['status'] in('classified','identified') and r['source_file'] in files]
    print(g,len(l),'(classified %d)'%sum(r['status']=='classified' for r in l))
    if len(sys.argv)>1 and sys.argv[1]==g:
        for r in l: print(' ',r['address'],r['name'],r['status'],r['source_file'])
