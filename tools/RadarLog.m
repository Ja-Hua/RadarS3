function RadarLog(port,secondsToRun,mode)
% RadarLog("COM5",30,"r") or RadarLog("COM5",30,"s")
% Close Arduino Serial Monitor first. Test endpoints before running!
if nargin<3, mode="r"; end
mode=string(mode);
assert(isscalar(mode)&&any(mode==["d","s","r"]));
validateattributes(secondsToRun,{'numeric'},{'positive','finite','scalar'});
dev=serialport(port,115200,"Timeout",1);
cleanup=onCleanup(@() write(dev,uint8('0'),"uint8"));
configureTerminator(dev,"LF"); pause(3); flush(dev);
write(dev,uint8(char(mode)),"uint8");
names={'ms','mode','angle_cmd_deg','raw_mm','pass_end','phase','center_deg','range_mm','gate_mm'};
f="radar_"+mode+"_"+string(datetime("now","Format","yyyyMMdd_HHmmss_SSS"))+".csv";
fid=fopen(f,"wt"); assert(fid>=0); fileGuard=onCleanup(@() fclose(fid));
fprintf(fid,'%s\n',strjoin(names,','));
clock0=tic; n=0;
while toc(clock0)<secondsToRun
    if dev.NumBytesAvailable<1, pause(0.005);continue;end
    line=strip(readline(dev));
    if ismissing(line),continue;end
    if isempty(regexp(char(line),'^\d+,[srd],-?\d+,-?\d+,[01],[A-Z]+,-?\d+,\d+,\d+$','once'))
        disp(line);continue;
    end
    fprintf(fid,'%s\n',char(line)); n=n+1;
end
clear cleanup fileGuard dev
assert(n>0,"No data. Check UART, COM and sensor.");
T=readtable(f,'TextType','string'); P=T(T.pass_end==1,:);
disp(f);fprintf('%d samples, %d complete passes\n',n,height(P));
if height(P)<2,return;end
dt=diff(P.ms)/1000;
% Phase at end of pass k determines sweep k+1.
q=P.phase(1:end-1);
for state=["SEARCH","LOCK","TRACK","LOST"]
    a=dt(q==state & dt>0);
    if ~isempty(a),fprintf('%s n=%d median %.3f s (%.2f Hz)\n',char(state),numel(a),median(a),1/median(a));end
end
figure('Name',"RadarS3 "+mode); tiledlayout(2,1);
nexttile; ok=T.raw_mm>=100 & T.raw_mm<=1000;
scatter(T.ms(ok)/1000,T.raw_mm(ok)/10,10,T.angle_cmd_deg(ok),'filled');colorbar
ylabel('Raw distance (cm)');title('Color = commanded bearing (deg)'); grid on
nexttile; good=P.phase=="TRACK"; b=P.center_deg; b(~good)=NaN;
plot(P.ms/1000,b,'o-');ylim([-65 65]);xlabel('Board time (s)');ylabel('Track bearing (deg)');grid on
end
