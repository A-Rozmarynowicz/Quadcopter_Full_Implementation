clear;

port = "COM8";
baudrate = 115200;

% s = Open_Port(port, baudrate);

pause(1);

N=5;
constraints = nan([N, 3]);
constraints(1, 1) = 0.0;
constraints(1, 2) = 0.0;
constraints(2, 2) = 0.0;
for i=1:N
    constraints(i, 3) = 0.0;
end


% C_Ground_Station_Continue_From_Initial_State(s)

% Listen(s)
% C_Master_LGHS_Start_All_Config(s)
% C_Enable_Distance_Requests(s)
% d = Read_Distances_ESP32(s, 5)
% [P, dFit, residuals, rmse] = Estimate_LGHS_Positions_lsqnonlin(d)
% Visualize_Lighthouses(P, d, 5)
% 
% Send_Positions_ESP32(P, s, 5)
% C_MATLAB_Transmission_Correct(s)

% Send_Command(Commands.REQUEST_CURRENT_LGH_STATE, s, [4])
% C_Change_UWB_Settings(s, 255, 5, 1000, 2000)